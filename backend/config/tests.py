from unittest.mock import patch

from django.db import OperationalError, connection
from django.test import TestCase


class HealthTests(TestCase):
    def test_ok_when_the_database_answers(self):
        response = self.client.get('/api/health')
        self.assertEqual(response.status_code, 200)
        self.assertEqual(response.json(), {'status': 'ok', 'database': connection.vendor})

    def test_503_when_the_database_is_down(self):
        with patch.object(connection, 'cursor', side_effect=OperationalError):
            response = self.client.get('/api/health')
        self.assertEqual(response.status_code, 503)
