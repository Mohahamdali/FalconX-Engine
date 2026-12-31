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

from ..emails import read_verify_token, send_verification_email
from ..helpers import error, text_from
from ..models import User


class VerifyThrottle(AnonRateThrottle):
    scope = "verify"
    rate = "10/min"


class ResendThrottle(AnonRateThrottle):
    scope = "resend"
    rate = "3/min"


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@throttle_classes([VerifyThrottle])
def verify_email(request):
    try:
        data = read_verify_token(text_from(request, "token"))
    except BadSignature:
        return error(None, "This link is not valid or is too old.")

    found = User.objects.filter(id=data["id"], email=data["email"]).update(is_email_verified=True)
    if not found:
        return error(None, "This link is not valid or is too old.")
    return Response(status=204)


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@throttle_classes([ResendThrottle])
def resend_verification(request):
    email = text_from(request, "email").strip().lower()
    if not email:
        return error("email", "Email is required.")

    user = User.objects.filter(email=email, is_email_verified=False).first()
    if user:
        send_verification_email(user)
    return Response(status=204)
