import json
import os
import socket

import redis.asyncio as aioredis
from channels.generic.websocket import AsyncWebsocketConsumer
from channels.layers import get_channel_layer

options = ("apple", "pear", "banana")
name = "poll:votes"
_redis = None

room="poll_room"

def get_redis():
    global _redis
    if _redis is None:
        _redis = aioredis.Redis(host=os.environ.get("REDIS_HOST", "127.0.0.1"),
                                decode_responses=True)
    return _redis


async def add_vote(vote):
    await get_redis().hincrby(name, vote, 1)
    await get_channel_layer().group_send(
        room, {"type": "vote_update", "counts": await get_counts()}
    )

async def get_counts():
    raw = await get_redis().hgetall(name)
    return {o: int(raw.get(o, 0)) for o in options}


class Consumer(AsyncWebsocketConsumer):
    room_group_name = room

    async def connect(self):
        await self.channel_layer.group_add(self.room_group_name, self.channel_name)
        await self.accept()
        await self.send(text_data=json.dumps({
            "counts": await get_counts(),
            "inst": socket.gethostname(),
        }))

    async def disconnect(self, close_code):
        await self.channel_layer.group_discard(self.room_group_name, self.channel_name)

    async def receive(self, text_data):
        try:
            vote = json.loads(text_data).get("vote")
        except (ValueError, AttributeError):
            return
        if vote not in options:
            return
        await add_vote(vote)

    async def vote_update(self, event):
        await self.send(text_data=json.dumps({
            "counts": event["counts"],
            "inst": socket.gethostname(),
        }))
