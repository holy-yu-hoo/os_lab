import socket
import json
from django.shortcuts import render
from django.http import JsonResponse
from django.views.decorators.csrf import csrf_exempt
from django.views.decorators.http import require_POST


from .chan import options, add_vote, get_counts

def index(request):
    return render(request, 'index.html', {'cont_inst': socket.gethostname()})


async def stats(request):
    return JsonResponse({"counts": await get_counts(), "inst": socket.gethostname()})


@csrf_exempt
@require_POST
async def vote(request):
    try:
        v = json.loads(request.body).get("vote")
    except (ValueError, AttributeError):
        v = request.POST.get("vote")
    if v not in options:
        return JsonResponse({"error": f"vote must be one of {options}"}, status=400)
    await add_vote(v)
    return JsonResponse({"counts": await get_counts(), "inst": socket.gethostname()})