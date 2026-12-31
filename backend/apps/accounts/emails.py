import logging

from django.conf import settings
from django.contrib.auth.tokens import default_token_generator
from django.core import signing
from django.core.mail import send_mail

logger = logging.getLogger(__name__)

ONE_HOUR = 60 * 60
ONE_DAY = ONE_HOUR * 24


def make_verify_token(user):
    return signing.dumps({"id": user.id, "email": user.email}, salt="verify-email")


def read_verify_token(token):
    return signing.loads(token, salt="verify-email", max_age=ONE_DAY)


def make_reset_token(user):
    data = {"id": user.id, "check": default_token_generator.make_token(user)}
    return signing.dumps(data, salt="reset-password")


def read_reset_token(token):
    return signing.loads(token, salt="reset-password", max_age=ONE_HOUR)


def send_verification_email(user):
    send_link(
        user,
        title="Confirm your FalconX email",
        button="Confirm my email",
        link=f"{settings.SITE_URL}/verify-email?token={make_verify_token(user)}",
        note="The link works for 24 hours. If you did not create an account, ignore this email.",
    )


def send_reset_email(user):
    send_link(
        user,
        title="Choose a new FalconX password",
        button="Choose a new password",
        link=f"{settings.SITE_URL}/reset-password?token={make_reset_token(user)}",
        note="The link works once, for 1 hour. If you did not ask for it, ignore this email.",
    )


def send_link(user, title, button, link, note):
    text = f"{title}:\n\n{link}\n\n{note}"
    html = f"""
        <div style="font-family: sans-serif; font-size: 16px; color: #10252a">
          <h1 style="font-size: 24px">{title}</h1>
          <p style="margin: 28px 0">
            <a href="{link}" style="background: #3fe0b0; color: #061214; padding: 14px 24px;
              border-radius: 12px; font-weight: bold; text-decoration: none">{button}</a>
          </p>
          <p>{note}</p>
        </div>
    """
    try:
        send_mail(title, text, None, [user.email], html_message=html)
    except OSError as problem:
        logger.error("Email '%s' not sent to user %s: %s", title, user.id, problem)
