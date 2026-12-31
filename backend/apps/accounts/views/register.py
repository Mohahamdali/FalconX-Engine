import re
import unicodedata
from datetime import datetime

from django.contrib.auth.password_validation import validate_password
from django.core.exceptions import ValidationError
from django.core.validators import validate_email
from django.db import IntegrityError, transaction
from django.utils import timezone
from rest_framework.decorators import (
    api_view,
    authentication_classes,
    permission_classes,
    throttle_classes,
)
from rest_framework.permissions import AllowAny
from rest_framework.response import Response
from rest_framework.throttling import AnonRateThrottle

from ..emails import send_verification_email
from ..models import User, age_on, validate_adult

FIELDS = ["first_name", "last_name", "email", "password", "date_of_birth", "phone", "country"]


class RegisterThrottle(AnonRateThrottle):
    scope = "register"
    rate = "5/min"


def error(field, message, status=400):
    return Response({"field": field, "error": message}, status=status)


def has_control_characters(text):
    return any(unicodedata.category(letter) in ("Cc", "Cs") for letter in text)


@api_view(["POST"])
@authentication_classes([])
@permission_classes([AllowAny])
@throttle_classes([RegisterThrottle])
def register(request):
    try:
        data = request.data
    except RecursionError:
        return error(None, "The JSON is not valid.")
    if not isinstance(data, dict):
        return error(None, "Send a JSON object.")

    for field in FIELDS:
        value = data.get(field, "")
        if not isinstance(value, str):
            return error(field, "This must be text.")
        if has_control_characters(value):
            return error(field, "This contains characters that are not allowed.")

    first_name = data.get("first_name", "").strip()
    last_name = data.get("last_name", "").strip()
    email = data.get("email", "").strip().lower()
    password = data.get("password", "")
    date_of_birth = data.get("date_of_birth", "").strip()
    phone = re.sub(r"[ ()-]", "", data.get("phone", ""))
    country = data.get("country", "").strip().upper()

    if not first_name:
        return error("first_name", "First name is required.")
    if len(first_name) > 100:
        return error("first_name", "First name is too long.")

    if not last_name:
        return error("last_name", "Last name is required.")
    if len(last_name) > 100:
        return error("last_name", "Last name is too long.")

    if not email:
        return error("email", "Email is required.")
    if len(email) > 254:
        return error("email", "Email is too long.")
    try:
        validate_email(email)
    except ValidationError:
        return error("email", "Email is not valid.")

    if not date_of_birth:
        return error("date_of_birth", "Date of birth is required.")
    try:
        date_of_birth = datetime.strptime(date_of_birth, "%Y-%m-%d").date()
    except ValueError:
        return error("date_of_birth", "Use the format YYYY-MM-DD.")
    try:
        validate_adult(date_of_birth)
    except ValidationError as problem:
        return error("date_of_birth", problem.messages[0])
    if age_on(date_of_birth, timezone.localdate()) > 120:
        return error("date_of_birth", "Date of birth is not valid.")

    if phone and not re.fullmatch(r"\+?[0-9]{7,15}", phone):
        return error("phone", "Phone number is not valid.")
    if country and not re.fullmatch(r"[A-Z]{2}", country):
        return error("country", "Use a two-letter country code, like MA.")

    if not password:
        return error("password", "Password is required.")
    if len(password) > 128:
        return error("password", "Password is too long.")
    try:
        validate_password(password, User(email=email, first_name=first_name, last_name=last_name))
    except ValidationError as problem:
        return error("password", " ".join(problem.messages))

    if User.objects.filter(email=email).exists():
        return error("email", "This email is already used.", status=409)
    try:
        with transaction.atomic():
            user = User.objects.create_user(
                email=email,
                password=password,
                first_name=first_name,
                last_name=last_name,
                date_of_birth=date_of_birth,
                phone=phone,
                country=country,
            )
    except IntegrityError:
        return error("email", "This email is already used.", status=409)

    send_verification_email(user)
    return Response(
        {
            "id": user.id,
            "email": user.email,
            "first_name": user.first_name,
            "last_name": user.last_name,
        },
        status=201,
    )
