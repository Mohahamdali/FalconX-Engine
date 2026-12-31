import json
import re
from datetime import date, timedelta
from io import BytesIO
from unittest.mock import patch
from urllib.error import HTTPError

from django.conf import settings
from django.core import mail, signing
from django.core.cache import cache
from django.core.mail import EmailMultiAlternatives
from django.test import SimpleTestCase, TestCase, override_settings
from django.utils import timezone

from ..brevo_backend import BrevoEmailBackend
from ..emails import make_verify_token
from ..models import User
from .test_register import PERSON

ACCOUNTS = "/api/accounts/"


class VerifyEmailTests(TestCase):
    def setUp(self):
        cache.clear()
        self.addCleanup(cache.clear)

    def post(self, path, **data):
        return self.client.post(ACCOUNTS + path, data, content_type="application/json")

    def make_user(self, **changes):
        values = {**PERSON, "date_of_birth": date(1990, 5, 20), **changes}
        return User.objects.create_user(**values)

    def is_verified(self):
        return User.objects.get().is_email_verified

    def test_register_then_link_then_login(self):
        self.assertEqual(self.post("register/", **PERSON).status_code, 201)
        login = {"email": PERSON["email"], "password": PERSON["password"]}
        self.assertEqual(self.post("login/", **login).status_code, 403)

        message = mail.outbox[0]
        self.assertEqual(message.to, [PERSON["email"]])
        link = re.search(r"http\S+", message.body)[0]
        self.assertTrue(link.startswith(f"{settings.SITE_URL}/verify-email?token="))
        self.assertIn(link, message.alternatives[0].content)

        token = link.split("token=")[1]
        self.assertEqual(self.post("verify-email/", token=token).status_code, 204)
        self.assertEqual(self.post("login/", **login).status_code, 200)

    def test_opening_the_link_twice_is_fine(self):
        token = make_verify_token(self.make_user())
        self.assertEqual(self.post("verify-email/", token=token).status_code, 204)
        self.assertEqual(self.post("verify-email/", token=token).status_code, 204)

    def test_link_stops_working_after_a_day(self):
        token = make_verify_token(self.make_user())
        tomorrow = timezone.now().timestamp() + timedelta(days=1, minutes=1).total_seconds()
        with patch("django.core.signing.time.time", return_value=tomorrow):
            self.assertEqual(self.post("verify-email/", token=token).status_code, 400)
        self.assertFalse(self.is_verified())

    def test_bad_tokens(self):
        user = self.make_user()
        other_purpose = signing.dumps({"id": user.id, "email": user.email}, salt="other")
        bad = ["", None, 5, "abc", "\ud800", "é:é:é", make_verify_token(user) + "x", other_purpose]
        for token in bad:
            cache.clear()
            with self.subTest(token=token):
                self.assertEqual(self.post("verify-email/", token=token).status_code, 400)
        self.assertFalse(self.is_verified())

    def test_old_link_fails_after_the_email_changed(self):
        user = self.make_user()
        token = make_verify_token(user)
        user.email = "new@example.com"
        user.save()
        self.assertEqual(self.post("verify-email/", token=token).status_code, 400)

    def test_resend_answers_the_same_for_everyone(self):
        self.make_user()
        self.make_user(email="done@example.com", is_email_verified=True)
        for email in [" Mona@Example.com ", "done@example.com", "nobody@example.com"]:
            self.assertEqual(self.post("resend-verification/", email=email).status_code, 204)
        self.assertEqual([message.to for message in mail.outbox], [[PERSON["email"]]])

    def test_resend_needs_an_email_and_has_a_limit(self):
        statuses = [self.post("resend-verification/").status_code for _ in range(4)]
        self.assertEqual(statuses, [400, 400, 400, 429])

    def test_register_still_works_when_brevo_is_down(self):
        with (
            patch("apps.accounts.emails.send_mail", side_effect=OSError("down")),
            self.assertLogs("apps.accounts.emails", "ERROR"),
        ):
            self.assertEqual(self.post("register/", **PERSON).status_code, 201)


@override_settings(
    BREVO_API_KEY="key", BREVO_SENDER_EMAIL="hi@example.com", BREVO_SENDER_NAME="FalconX"
)
class BrevoBackendTests(SimpleTestCase):
    def send(self):
        message = EmailMultiAlternatives("Hello", "text", to=["mona@example.com"])
        message.attach_alternative("<p>html</p>", "text/html")
        return BrevoEmailBackend(alias="default").send_messages([message])

    @patch("apps.accounts.brevo_backend.urlopen")
    def test_sends_what_brevo_expects(self, urlopen):
        self.assertEqual(self.send(), 1)
        request = urlopen.call_args.args[0]
        self.assertEqual(request.get_header("Api-key"), "key")
        self.assertEqual(
            json.loads(request.data),
            {
                "sender": {"name": "FalconX", "email": "hi@example.com"},
                "to": [{"email": "mona@example.com"}],
                "subject": "Hello",
                "textContent": "text",
                "htmlContent": "<p>html</p>",
            },
        )

    @patch("apps.accounts.brevo_backend.urlopen")
    def test_shows_why_brevo_refused(self, urlopen):
        urlopen.side_effect = HTTPError("", 401, "", {}, BytesIO(b"Key not found"))
        with self.assertRaisesMessage(OSError, "Brevo answered 401: Key not found"):
            self.send()
