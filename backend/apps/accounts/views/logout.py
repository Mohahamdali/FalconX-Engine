from django.contrib.auth import logout as end_session
from rest_framework.decorators import api_view, permission_classes
from rest_framework.permissions import AllowAny
from rest_framework.response import Response


@api_view(["POST"])
@permission_classes([AllowAny])
def logout(request):
    end_session(request)
    return Response(status=204)
