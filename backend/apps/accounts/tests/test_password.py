import re
from datetime import date
from unittest.mock import patch

from django.core import mail
from django.core.cache import cache
from django.test import Client, TestCase
from django.utils import timezone

from ..emails import make_reset_token, make_verify_token
from ..models import User
from .test_register import PERSON

ACCOUNTS = "/api/accounts/"
NEW_PASSWORD = "another-long-one-77"


class PasswordTests(TestCase):
    def setUp(self):
        cache.clear()
        self.addCleanup(cache.clear)
        self.user = User.objects.create_user(**{**PERSON, "date_of_birth": date(1990, 5, 20)})

    def post(self, path, **data):
        return self.client.post(ACCOUNTS + path, data, content_type="application/json")

    def assertPassword(self, password):
        self.user.refresh_from_db()
        self.assertTrue(self.user.check_password(password))

    def test_forgot_then_reset_then_login(self):
        self.assertEqual(self.post("forgot-password/", email=" Mona@Example.com ").status_code, 204)
        token = re.search(r"/reset-password\?token=(\S+)", mail.outbox[0].body)[1]
        response = self.post("reset-password/", token=token, password=NEW_PASSWORD)
        self.assertEqual(response.status_code, 204)
        login = self.post("login/", email=PERSON["email"], password=NEW_PASSWORD)
        self.assertEqual(login.status_code, 200)

    def test_link_works_once(self):
        token = make_reset_token(self.user)
        self.post("reset-password/", token=token, password=NEW_PASSWORD)
        again = self.post("reset-password/", token=token, password="a-third-password-5")
        self.assertEqual(again.status_code, 400)
        self.assertPassword(NEW_PASSWORD)

    def test_link_stops_working_after_an_hour(self):
        token = make_reset_token(self.user)
        later = timezone.now().timestamp() + 61 * 60
        with patch("django.core.signing.time.time", return_value=later):
            response = self.post("reset-password/", token=token, password=NEW_PASSWORD)
        self.assertEqual(response.status_code, 400)
        self.assertPassword(PERSON["password"])

    def test_bad_tokens(self):
        for token in ["", None, "abc", "\ud800", make_verify_token(self.user)]:
            with self.subTest(token=token):
                response = self.post("reset-password/", token=token, password=NEW_PASSWORD)
                self.assertEqual(response.status_code, 400)
                self.assertIsNone(response.json()["field"])
        self.assertPassword(PERSON["password"])

    def test_weak_password_is_refused_and_the_link_still_works(self):
        token = make_reset_token(self.user)
        for password in ["", "short", "password123", "x" * 129]:
            response = self.post("reset-password/", token=token, password=password)
            with self.subTest(password=password):
                self.assertEqual(response.status_code, 400)
                self.assertEqual(response.json()["field"], "password")
        response = self.post("reset-password/", token=token, password=NEW_PASSWORD)
        self.assertEqual(response.status_code, 204)

    def test_reset_logs_out_every_device(self):
        phone = Client()
        phone.force_login(self.user)
        self.assertEqual(phone.get(ACCOUNTS + "me/").status_code, 200)
        self.post("reset-password/", token=make_reset_token(self.user), password=NEW_PASSWORD)
        self.assertEqual(phone.get(ACCOUNTS + "me/").status_code, 403)

    def test_forgot_answers_the_same_for_unknown_and_disabled_users(self):
        User.objects.update(is_active=False)
        for email in ["nobody@example.com", PERSON["email"]]:
            self.assertEqual(self.post("forgot-password/", email=email).status_code, 204)
        self.assertEqual(mail.outbox, [])

    def test_forgot_has_a_limit(self):
        statuses = [self.post("forgot-password/").status_code for _ in range(4)]
        self.assertEqual(statuses, [400, 400, 400, 429])
