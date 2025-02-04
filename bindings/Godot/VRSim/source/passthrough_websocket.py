import asyncio
import websockets
from time import time_ns
from datetime import datetime
from pathlib import Path
import linecache
import os

HOST_IP = "172.28.181.201"
HOST_PORT = 8000
SERVE_IP = "192.168.2.34"
EXTERNAL_PORT = 8010

# RECORD = True


# class Bridge():

#     connected = False
#     websocket_clients = []

#     server_buffer = []

#     clientID = 0
#     client_buffer = {}
#     client_connection = {}

#     @classmethod
#     async def run(cls):
#         self = cls()
#         async with websockets.serve(self.handler, SERVE_IP, EXTERNAL_PORT):
#             print("Server Hosted")
#             await asyncio.Future()

#     async def handler(self,websocket):
#         consumer_task = asyncio.create_task(server_consumer(websocket))
#         producer_task = asyncio.create_task(server_producer(websocket))
#         done, pending = await asyncio.wait(
#             [consumer_task, producer_task],
#             return_when=asyncio.FIRST_COMPLETED,
#         )
#         for task in pending:
#             task.cancel()    

#     async def server_consumer(self,ws):
#         try:
#             async for message in ws:
#                 external_messages.append(message)
#                 await asyncio.sleep(0.01)
#         except KeyboardInterrupt:
#             return


#     async def server_producer(self,ws):
#             pass

#     async def newClient(self):
#         async with websockets.connect(f"ws://{HOST_IP}:{HOST_PORT}") as ws:
#             self.clientID += 1
#             self.client_connection[self.clientID] = True
#             print("New client connected to VRSim")
#             consumer_task = asyncio.create_task(self.client_consumer(self.clientID, ws))
#             producer_task = asyncio.create_task(self.client_producer(self.clientID, ws))
#             done, pending = await asyncio.wait(
#                 [consumer_task, producer_task],
#                 return_when=asyncio.FIRST_COMPLETED,
#             )
#             for task in pending:
#                 task.cancel()

#     async def client_consumer(self, id, ws):
#         try:
#             async for message in ws:
#                 self.client_buffer[id].append(message)
#         except KeyboardInterrupt:
#             return
        
#     async def client_producer(self, id, ws):
#         pass

# if __name__ == "__main__":
#     asyncio.run(Bridge.run())

internal_connected = False
interal_messages = []
external_messages = []


async def internal():
    global internal_connected
    async def consumer(websocket):
        global interal_messages
        try:
            async for message in websocket:
                interal_messages.append(message)
        except KeyboardInterrupt:
            return
    async def producer(websocket):
        global external_messages
        try:
            while True:
                futures = []
                for msg in external_messages:
                    futures.append(websocket.send(msg))
                external_messages.clear()
                await asyncio.gather(*futures)
                await asyncio.sleep(0.1)
        except KeyboardInterrupt:
            return
        
    async with websockets.connect(f"ws://{HOST_IP}:{HOST_PORT}") as websocket:
        internal_connected = True
        consumer_task = asyncio.create_task(consumer(websocket))
        producer_task = asyncio.create_task(producer(websocket))
        done, pending = await asyncio.wait(
            [consumer_task, producer_task],
            return_when=asyncio.FIRST_COMPLETED,
        )
        for task in pending:
            task.cancel()

async def external():
    async def consumer(websocket):
        global external_messages
        try:
            async for message in websocket:
                external_messages.append(message)
                await asyncio.sleep(0.01)
        except KeyboardInterrupt:
            return
    async def producer(websocket):
        global interal_messages
        try:
            while True:
                futures = []
                for msg in interal_messages:
                    # print("-> ", msg)
                    futures.append(websocket.send(msg))
                interal_messages.clear()
                await asyncio.gather(*futures)
                await asyncio.sleep(0.1)
        except KeyboardInterrupt:
            return
    async def handler(websocket):
        consumer_task = asyncio.create_task(consumer(websocket))
        producer_task = asyncio.create_task(producer(websocket))
        done, pending = await asyncio.wait(
            [consumer_task, producer_task],
            return_when=asyncio.FIRST_COMPLETED,
        )
        for task in pending:
            task.cancel()

    async with websockets.serve(handler, SERVE_IP, EXTERNAL_PORT):
        print("Server Hosted")
        await asyncio.Future()

async def main():
    await asyncio.gather(
        internal(),
        external()
    )


if __name__ == "__main__":
    asyncio.run(main())