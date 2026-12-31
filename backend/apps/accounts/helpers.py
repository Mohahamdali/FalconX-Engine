import unicodedata

from rest_framework.response import Response


def error(field, message, status=400):
    return Response({"field": field, "error": message}, status=status)


def has_control_characters(text):
    return any(unicodedata.category(letter) in ("Cc", "Cs") for letter in text)


def text_from(request, field):
    value = request.data.get(field) if isinstance(request.data, dict) else None
    if not isinstance(value, str) or has_control_characters(value):
        return ""
    return value
