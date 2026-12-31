from django.contrib import admin
from django.contrib.auth.admin import UserAdmin as DjangoUserAdmin

from .models import User

PERSONAL_FIELDS = ('first_name', 'last_name', 'date_of_birth', 'phone', 'country')


@admin.register(User)
class UserAdmin(DjangoUserAdmin):
    ordering = ('email',)
    list_display = ('email', 'first_name', 'last_name', 'is_email_verified', 'is_staff')
    search_fields = ('email', 'first_name', 'last_name')
    readonly_fields = ('last_login', 'date_joined', 'updated_at')
    fieldsets = (
        (None, {'fields': ('email', 'password', 'is_email_verified')}),
        ('Personal', {'fields': PERSONAL_FIELDS}),
        ('Permissions', {'fields': ('is_active', 'is_staff', 'is_superuser', 'groups', 'user_permissions')}),
        ('Dates', {'fields': ('last_login', 'date_joined', 'updated_at')}),
    )
    add_fieldsets = (
        (None, {'fields': ('email', 'usable_password', 'password1', 'password2')}),
        ('Personal', {'fields': PERSONAL_FIELDS}),
    )
