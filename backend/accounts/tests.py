from django.contrib.auth import get_user_model
from django.db import IntegrityError
from django.test import TestCase


class UserTests(TestCase):
    def test_password_is_stored_as_a_hash(self):
        user = get_user_model().objects.create_user("mona", "mona@example.com", "a-long-password")
        self.assertNotEqual(user.password, "a-long-password")
        self.assertTrue(user.check_password("a-long-password"))

    def test_email_must_be_unique(self):
        users = get_user_model().objects
        users.create_user("mona", "mona@example.com", "a-long-password")
        with self.assertRaises(IntegrityError):
            users.create_user("omar", "mona@example.com", "a-long-password")
