from datetime import date

from django.contrib.sessions.models import Session
from django.test import Client, TestCase

from ..models import User

URL = "/api/accounts/logout/"


class LogoutTests(TestCase):
    def setUp(self):
        self.user = User.objects.create_user(
            email="mona@example.com",
            password="a-long-password-42",
            first_name="Mona",
            last_name="Ali",
            date_of_birth=date(1990, 5, 20),
        )
        self.client.force_login(self.user)

    def test_logs_out(self):
        response = self.client.post(URL)
        self.assertEqual(response.status_code, 204)
        self.assertNotIn("_auth_user_id", self.client.session)
        self.assertEqual(Session.objects.count(), 0)

    def test_other_devices_stay_logged_in(self):
        phone = Client()
        phone.force_login(self.user)
        self.client.post(URL)
        self.assertEqual(phone.session["_auth_user_id"], str(self.user.id))

    def test_logging_out_twice_is_fine(self):
        self.client.post(URL)
        self.assertEqual(self.client.post(URL).status_code, 204)

    def test_another_website_cannot_log_you_out(self):
        browser = Client(enforce_csrf_checks=True)
        browser.force_login(self.user)
        self.assertEqual(browser.post(URL).status_code, 403)
        self.assertIn("_auth_user_id", browser.session)

    def test_get_does_not_log_out(self):
        self.assertEqual(self.client.get(URL).status_code, 405)
        self.assertIn("_auth_user_id", self.client.session)
