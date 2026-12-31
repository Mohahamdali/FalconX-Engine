from datetime import date

from django.contrib.auth import get_user_model
from django.core.exceptions import ValidationError
from django.db import IntegrityError
from django.test import TestCase
from django.urls import reverse

from ..models import age_on, validate_adult

PASSWORD = 'a-long-password-42'
PERSON = {'first_name': 'Mona', 'last_name': 'Ali', 'date_of_birth': date(1990, 5, 20)}


class UserTests(TestCase):
    def create(self, email='mona@example.com'):
        return get_user_model().objects.create_user(email, PASSWORD, **PERSON)

    def test_password_is_stored_as_a_hash(self):
        user = self.create()
        self.assertNotEqual(user.password, PASSWORD)
        self.assertTrue(user.check_password(PASSWORD))

    def test_email_is_saved_in_lower_case(self):
        self.assertEqual(self.create(' Mona@Example.com ').email, 'mona@example.com')

    def test_email_must_be_unique(self):
        self.create()
        with self.assertRaises(IntegrityError):
            self.create('MONA@example.com')

    def test_email_is_required(self):
        with self.assertRaises(ValueError):
            self.create('')


class AgeTests(TestCase):
    def test_age_changes_on_the_birthday(self):
        self.assertEqual(age_on(date(2000, 6, 15), date(2018, 6, 14)), 17)
        self.assertEqual(age_on(date(2000, 6, 15), date(2018, 6, 15)), 18)

    def test_leap_day_birthday(self):
        self.assertEqual(age_on(date(2004, 2, 29), date(2022, 2, 28)), 17)
        self.assertEqual(age_on(date(2004, 2, 29), date(2022, 3, 1)), 18)

    def test_children_are_rejected(self):
        validate_adult(date(1990, 1, 1))
        with self.assertRaises(ValidationError):
            validate_adult(date.today())


class AdminTests(TestCase):
    def setUp(self):
        admin = get_user_model().objects.create_superuser('admin@example.com', PASSWORD, **PERSON)
        self.client.force_login(admin)

    def add(self, birth_date):
        return self.client.post(reverse('admin:accounts_user_add'), {
            'email': 'omar@example.com', 'usable_password': 'true',
            'password1': PASSWORD, 'password2': PASSWORD,
            'first_name': 'Omar', 'last_name': 'Said', 'date_of_birth': birth_date,
        })

    def test_admin_can_add_and_open_a_user(self):
        self.assertEqual(self.add('1990-01-01').status_code, 302)
        user = get_user_model().objects.get(email='omar@example.com')
        self.assertTrue(user.check_password(PASSWORD))
        page = self.client.get(reverse('admin:accounts_user_change', args=[user.pk]))
        self.assertContains(page, 'omar@example.com')
        self.assertContains(self.client.get(reverse('admin:accounts_user_changelist')), 'omar@example.com')

    def test_admin_cannot_add_a_child(self):
        self.assertEqual(self.add(date.today().isoformat()).status_code, 200)
        self.assertFalse(get_user_model().objects.filter(email='omar@example.com').exists())
