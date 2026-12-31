from django.urls import path

from .views.login import login
from .views.logout import logout
from .views.me import me
from .views.password import forgot_password, reset_password
from .views.register import register
from .views.verify_email import resend_verification, verify_email


urlpatterns = [
    path("register/", register),
    path("login/", login),
    path("logout/", logout),
    path("verify-email/", verify_email),
    path("resend-verification/", resend_verification),
    path("me/", me),
    path("forgot-password/", forgot_password),
    path("reset-password/", reset_password),
]
