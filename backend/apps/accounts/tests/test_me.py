from datetime import date

from django.test import TestCase

from ..models import User
from .test_register import PERSON

URL = "/api/accounts/me/"


class MeTests(TestCase):
    def test_shows_only_the_logged_in_user(self):
        user = User.objects.create_user(**{**PERSON, "date_of_birth": date(1990, 5, 20)})
        self.assertEqual(self.client.get(URL).status_code, 403)
        self.client.force_login(user)
        response = self.client.get(URL)
        self.assertEqual(response.status_code, 200)
        self.assertEqual(
            response.json(),
            {"id": user.id, "email": user.email, "first_name": "Mona", "last_name": "Ali"},
        )
