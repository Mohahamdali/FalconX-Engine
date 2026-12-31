from django.contrib.auth.password_validation import validate_password
from django.contrib.auth.tokens import default_token_generator
from django.core.exceptions import ValidationError
from django.core.signing import BadSignature
from rest_framework.decorators import (
    api_view,
    authentication_classes,
    permission_classes,
    throttle_classes,
)
from rest_framework.permissions import AllowAny
from rest_framework.response import Response
from rest_framework.throttling import AnonRateThrottle

from ..emails import read_reset_token, send_reset_email
from ..helpers import error, text_from
from ..models import User

BAD_LINK = "This link is not valid, was already used, or is too old."


class ForgotThrottle(AnonRateThrottle):
    scope = "forgot"
    rate = "3/min"


class ResetThrottle(AnonRateThrottle):
    scope = "reset"
    rate = "10/min"


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@throttle_classes([ForgotThrottle])
def forgot_password(request):
    email = text_from(request, "email").strip().lower()
    if not email:
        return error("email", "Email is required.")

    user = User.objects.filter(email=email, is_active=True).first()
    if user:
        send_reset_email(user)
    return Response(status=204)


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@throttle_classes([ResetThrottle])
def reset_password(request):
    try:
        data = read_reset_token(text_from(request, "token"))
    except BadSignature:
        return error(None, BAD_LINK)

    user = User.objects.filter(id=data["id"], is_active=True).first()
    if not user or not default_token_generator.check_token(user, data["check"]):
        return error(None, BAD_LINK)

    password = text_from(request, "password")
    if not password:
        return error("password", "Password is required.")
    if len(password) > 128:
        return error("password", "Password is too long.")
    try:
        validate_password(password, user)
    except ValidationError as problem:
        return error("password", " ".join(problem.messages))

    user.set_password(password)
    user.is_email_verified = True
    user.save()
    return Response(status=204)
