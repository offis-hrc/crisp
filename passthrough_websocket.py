import asyncio
import websockets

HOST_IP = "172.28.176.1"
SERVE_IP = "192.168.188.88"
INTERNAL_PORT = 8000
EXTERNAL_PORT = 8010

interal_messages = []
external_messages = []

async def internal():
    async def consumer(websocket):
        global interal_messages
        try:
            async for message in websocket:
                # print(".. " , message , " ..")
                interal_messages.append(message)
        except KeyboardInterrupt:
            return
    async def producer(websocket):
        global external_messages
        try:
            while True:
                futures = []
                for msg in external_messages:
                    # print("<- ", msg)
                    futures.append(websocket.send(msg))
                external_messages.clear()
                await asyncio.gather(*futures)
                await asyncio.sleep(0.1)
        except KeyboardInterrupt:
            return
        
    async with websockets.connect(f"ws://{HOST_IP}:{INTERNAL_PORT}") as websocket:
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
                # print(".. " , message , " ..")
                external_messages.append(message)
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
        await asyncio.Future()

async def main():
    await asyncio.gather(
        internal(),
        # external()
    )

if __name__ == "__main__":
    asyncio.run(main())