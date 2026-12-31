from datetime import date
from unittest.mock import patch

from django.core.cache import cache
from django.test import TestCase

from ..models import User
from ..views.register import RegisterThrottle

URL = "/api/accounts/register/"
PERSON = {
    "first_name": "Mona",
    "last_name": "Ali",
    "email": "mona@example.com",
    "password": "a-long-password-42",
    "date_of_birth": "1990-05-20",
}


class RegisterTests(TestCase):
    def setUp(self):
        no_limit = patch.object(RegisterThrottle, "allow_request", return_value=True)
        no_limit.start()
        self.addCleanup(no_limit.stop)

    def register(self, **changes):
        return self.client.post(URL, {**PERSON, **changes}, content_type="application/json")

    def assertRejected(self, field, value, status=400):
        response = self.register(**{field: value})
        with self.subTest(field=field, value=value):
            self.assertEqual(response.status_code, status)
            self.assertEqual(response.json()["field"], field)

    def test_creates_a_user(self):
        response = self.register(
            first_name=" Mona ", email=" Mona@Example.com ", phone="+212 (6) 12-34-56-78", country="ma"
        )
        self.assertEqual(response.status_code, 201)
        user = User.objects.get()
        self.assertEqual(
            response.json(),
            {"id": user.id, "email": "mona@example.com", "first_name": "Mona", "last_name": "Ali"},
        )
        self.assertEqual((user.phone, user.country), ("+212612345678", "MA"))
        self.assertEqual(user.date_of_birth, date(1990, 5, 20))
        self.assertTrue(user.check_password(PERSON["password"]))
        self.assertTrue(user.password.startswith("argon2"))

    def test_arabic_names(self):
        self.assertEqual(self.register(first_name="محمد", last_name="العلوي").status_code, 201)
        self.assertEqual(User.objects.get().first_name, "محمد")

    def test_user_cannot_make_themselves_admin(self):
        response = self.register(is_staff=True, is_superuser=True, is_email_verified=True, id=999)
        self.assertEqual(response.status_code, 201)
        user = User.objects.get()
        self.assertFalse(user.is_staff or user.is_superuser or user.is_email_verified)
        self.assertNotEqual(user.id, 999)

    def test_each_required_field(self):
        for field in PERSON:
            self.assertRejected(field, "")
            person = {name: value for name, value in PERSON.items() if name != field}
            response = self.client.post(URL, person, content_type="application/json")
            self.assertEqual((response.status_code, response.json()["field"]), (400, field))
        self.assertRejected("first_name", "   ")

    def test_wrong_types_and_characters(self):
        for field in [*PERSON, "phone", "country"]:
            for value in (None, 5, True, ["a"], {"a": 1}, "a\x00b", "a\nb"):
                self.assertRejected(field, value)
        self.assertFalse(User.objects.exists())

    def test_half_of_an_emoji_does_not_crash(self):
        body = '{"first_name": "\\ud800"}'
        response = self.client.post(URL, body, content_type="application/json")
        self.assertEqual((response.status_code, response.json()["field"]), (400, "first_name"))

    def test_body_that_is_not_an_object(self):
        for body in ("[]", '"text"', "5", "null", "{broken", "", "[" * 200000):
            with self.subTest(body=body[:10]):
                response = self.client.post(URL, body, content_type="application/json")
                self.assertEqual(response.status_code, 400)

    def test_bad_values(self):
        for value in ("mona", "mona@", "@example.com", "a b@example.com", "a" * 250 + "@example.com"):
            self.assertRejected("email", value)
        for value in ("short-1", "1234567890123", "mona@example.com", "password123", "x" * 129):
            self.assertRejected("password", value)
        for value in ("20-05-1990", "1990-02-30", "text", "1800-01-01", "2999-01-01", date.today().isoformat()):
            self.assertRejected("date_of_birth", value)
        for value in ("12", "abcdefgh", "+1234567890123456"):
            self.assertRejected("phone", value)
        for value in ("M", "MAR", "12"):
            self.assertRejected("country", value)
        self.assertRejected("first_name", "a" * 101)
        self.assertRejected("last_name", "a" * 101)
        self.assertFalse(User.objects.exists())

    def test_email_can_be_used_once(self):
        self.register()
        self.assertRejected("email", "MONA@example.com", status=409)
        self.assertEqual(User.objects.count(), 1)

    def test_two_requests_at_the_same_moment(self):
        self.register()
        with patch("apps.accounts.views.register.User.objects.filter") as search:
            search.return_value.exists.return_value = False
            self.assertRejected("email", PERSON["email"], status=409)
        self.assertEqual(User.objects.count(), 1)

    def test_get_is_not_allowed(self):
        self.assertEqual(self.client.get(URL).status_code, 405)


class RegisterLimitTests(TestCase):
    def setUp(self):
        cache.clear()
        self.addCleanup(cache.clear)

    def test_sixth_try_in_a_minute_is_stopped(self):
        codes = [self.client.post(URL, {}, content_type="application/json").status_code for _ in range(6)]
        self.assertEqual(codes, [400] * 5 + [429])
