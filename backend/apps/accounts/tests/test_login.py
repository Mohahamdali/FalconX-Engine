from datetime import date
from unittest.mock import patch

from django.core.cache import cache
from django.test import TestCase

from ..models import User
from ..views.login import LoginThrottle

URL = "/api/accounts/login/"
EMAIL = "mona@example.com"
PASSWORD = "a-long-password-42"


class LoginTests(TestCase):
    def setUp(self):
        no_limit = patch.object(LoginThrottle, "allow_request", return_value=True)
        no_limit.start()
        self.addCleanup(no_limit.stop)
        self.user = User.objects.create_user(
            email=EMAIL,
            password=PASSWORD,
            first_name="Mona",
            last_name="Ali",
            date_of_birth=date(1990, 5, 20),
            is_email_verified=True,
        )

    def login(self, email=EMAIL, password=PASSWORD):
        return self.client.post(
            URL, {"email": email, "password": password}, content_type="application/json"
        )

    def assertLoggedOut(self):
        self.assertNotIn("_auth_user_id", self.client.session)

    def test_logs_in(self):
        response = self.login(email=" Mona@Example.com ")
        self.assertEqual(response.status_code, 200)
        self.assertEqual(
            response.json(),
            {"id": self.user.id, "email": EMAIL, "first_name": "Mona", "last_name": "Ali"},
        )
        self.assertEqual(self.client.session["_auth_user_id"], str(self.user.id))
        self.assertTrue(response.cookies["sessionid"]["httponly"])

    def test_wrong_password_and_unknown_email_look_the_same(self):
        wrong_password = self.login(password="not-the-password")
        unknown_email = self.login(email="nobody@example.com")
        self.assertEqual(wrong_password.status_code, 401)
        self.assertEqual(unknown_email.status_code, 401)
        self.assertEqual(wrong_password.json(), unknown_email.json())
        self.assertLoggedOut()

    def test_disabled_user_cannot_log_in(self):
        User.objects.update(is_active=False)
        self.assertEqual(self.login().status_code, 401)
        self.assertLoggedOut()

    def test_unverified_user_cannot_log_in(self):
        User.objects.update(is_email_verified=False)
        self.assertEqual(self.login().status_code, 403)
        self.assertEqual(self.login(password="wrong").status_code, 401)
        self.assertLoggedOut()

    def test_bad_values(self):
        for field in ["email", "password"]:
            for value in ["", None, 5, ["a"], "a\x00b", "\ud800"]:
                with self.subTest(field=field, value=value):
                    response = self.login(**{field: value})
                    self.assertEqual(response.status_code, 400)
                    self.assertEqual(response.json()["field"], field)

    def test_body_must_be_a_json_object(self):
        for body in ["[]", '"text"', "not json", ""]:
            with self.subTest(body=body):
                response = self.client.post(URL, body, content_type="application/json")
                self.assertEqual(response.status_code, 400)

    def test_refuses_html_forms(self):
        response = self.client.post(URL, {"email": EMAIL, "password": PASSWORD})
        self.assertEqual(response.status_code, 415)
        self.assertLoggedOut()

    def test_get_is_not_allowed(self):
        self.assertEqual(self.client.get(URL).status_code, 405)


class LoginLimitTests(TestCase):
    def test_sixth_try_in_a_minute_is_refused(self):
        cache.clear()
        self.addCleanup(cache.clear)
        body = {"email": EMAIL, "password": "wrong"}
        statuses = [
            self.client.post(URL, body, content_type="application/json").status_code
            for _ in range(6)
        ]
        self.assertEqual(statuses, [401] * 5 + [429])
