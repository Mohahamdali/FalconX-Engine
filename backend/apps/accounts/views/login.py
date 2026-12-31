from django.contrib.auth import authenticate
from django.contrib.auth import login as start_session
from rest_framework.decorators import (
    api_view,
    authentication_classes,
    parser_classes,
    permission_classes,
    throttle_classes,
)
from rest_framework.parsers import JSONParser
from rest_framework.permissions import AllowAny
from rest_framework.response import Response
from rest_framework.throttling import AnonRateThrottle

from ..helpers import error, has_control_characters


class LoginThrottle(AnonRateThrottle):
    scope = "login"
    rate = "5/min"


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@parser_classes([JSONParser])
@throttle_classes([LoginThrottle])
def login(request):
    data = request.data
    if not isinstance(data, dict):
        return error(None, "Send a JSON object.")

    for field in ["email", "password"]:
        value = data.get(field)
        if not value:
            return error(field, f"{field.capitalize()} is required.")
        if not isinstance(value, str) or has_control_characters(value):
            return error(field, f"{field.capitalize()} is not valid.")

    email = data["email"].strip().lower()
    user = authenticate(request, email=email, password=data["password"])
    if user is None:
        return error(None, "Email or password is wrong.", status=401)
    if not user.is_email_verified:
        return error(None, "Confirm your email first. We sent you a link.", status=403)

    start_session(request, user)
    return Response(
        {
            "id": user.id,
            "email": user.email,
            "first_name": user.first_name,
            "last_name": user.last_name,
        }
    )
