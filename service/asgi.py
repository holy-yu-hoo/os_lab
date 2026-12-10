"""
ASGI config for service project.

It exposes the ASGI callable as a module-level variable named ``application``.

For more information on this file, see
https://docs.djangoproject.com/en/6.1/howto/deployment/asgi/
"""

import os
os.environ.setdefault('DJANGO_SETTINGS_MODULE', 'service.settings')

from django.core.asgi import get_asgi_application
asgi_app=get_asgi_application()
from channels.routing import ProtocolTypeRouter, URLRouter
from service.urls import websocket_urlpatterns

application = ProtocolTypeRouter({
    "http": asgi_app,
    "websocket": URLRouter(websocket_urlpatterns),
})
