import logging

from django.conf import settings
from django.core import signing
from django.core.mail import send_mail

logger = logging.getLogger(__name__)

SALT = "verify-email"
ONE_DAY = 60 * 60 * 24


def make_token(user):
    return signing.dumps({"id": user.id, "email": user.email}, salt=SALT)


def read_token(token):
    return signing.loads(token, salt=SALT, max_age=ONE_DAY)


def send_verification_email(user):
    link = f"{settings.SITE_URL}/verify-email?token={make_token(user)}"
    text = (
        f"Confirm your email to start using FalconX:\n\n{link}\n\n"
        "The link works for 24 hours. If you did not create an account, ignore this email."
    )
    html = f"""
        <div style="font-family: sans-serif; font-size: 16px; color: #10252a">
          <h1 style="font-size: 24px">Confirm your email</h1>
          <p>Confirm your email to start using FalconX.</p>
          <p style="margin: 28px 0">
            <a href="{link}" style="background: #3fe0b0; color: #061214; padding: 14px 24px;
              border-radius: 12px; font-weight: bold; text-decoration: none">Confirm my email</a>
          </p>
          <p>The link works for 24 hours. If you did not create an account, ignore this email.</p>
        </div>
    """
    try:
        send_mail("Confirm your FalconX email", text, None, [user.email], html_message=html)
    except OSError as problem:
        logger.error("Verification email not sent to user %s: %s", user.id, problem)
