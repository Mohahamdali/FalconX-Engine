import json
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from django.conf import settings
from django.core.mail.backends.base import BaseEmailBackend

URL = "https://api.brevo.com/v3/smtp/email"


class BrevoEmailBackend(BaseEmailBackend):
    def send_messages(self, messages):
        for message in messages:
            self.send(message)
        return len(messages)

    def send(self, message):
        data = {
            "sender": {"name": settings.BREVO_SENDER_NAME, "email": settings.BREVO_SENDER_EMAIL},
            "to": [{"email": email} for email in message.to],
            "subject": message.subject,
            "textContent": message.body,
        }
        for alternative in getattr(message, "alternatives", []):
            data["htmlContent"] = alternative.content

        request = Request(
            URL,
            data=json.dumps(data).encode(),
            headers={"api-key": settings.BREVO_API_KEY, "Content-Type": "application/json"},
        )
        try:
            urlopen(request, timeout=10).close()
        except HTTPError as problem:
            answer = problem.read().decode(errors="replace")
            raise OSError(f"Brevo answered {problem.code}: {answer}") from None
