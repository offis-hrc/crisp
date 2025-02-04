import asyncio
import websockets
from time import time_ns
from datetime import datetime
from pathlib import Path
import linecache
import os
from Router_pb2 import *

HOST_IP = "172.28.181.201"
SERVE_IP = "192.168.2.34"
INTERNAL_PORT = 8000
EXTERNAL_PORT = 8010

RECORD = True

internal_connected = False
interal_messages = []
external_messages = []

class Recorder():
    TIMELENGTH = 19
    def __init__(self, file_name : str = None, file_path = None) -> None:
        self.start_time = time_ns()
        if file_name == None:
            tmp = str(datetime.now()).split(".")[0]
            tmp = tmp.replace(" ", "_")
            file_name = tmp.replace(":", "-") + ".data" 
        self.file_name = file_name
        
        if file_path == None:
            file_path = Path(__file__).parent.absolute() / Path("recordings")
        
        file_path.mkdir(parents=True,exist_ok=True)
        self._path = file_path / Path(file_name)


        # self._file = open(self._path, "w")

    def runtime(self):
        return time_ns() - self.start_time

    def _time(self):
        t = str(self.runtime())
        return "0" * (self.TIMELENGTH - len(t)) + t
    
    def __call__(self, data):
        line = self._time() + str(data) + "\n"
        with open(self._path, "a") as f:
            f.write(line)

class Replay():
    TIMELENGTH = 19
    def __init__(self, file_name : str = None):
        if file_name != None and Path(file_name).exists():
            self._path = Path(file_name)
        else:
            default_path = Path(__file__).parent.absolute() / Path("recordings")
            files = os.listdir(default_path)
            paths = [os.path.join(default_path, basename) for basename in files]
            latest_file = max(paths, key=os.path.getctime)
            self._path = Path(latest_file)

        self.index = 0
        self._t = None
        self._d = None
        self._get_new = True
        self._running = True
        self.start_time = time_ns()

    def __call__(self):
        self._data()
        dt = time_ns() - self.start_time 
        return self._t < dt

    def get(self):
        print(self.index)
        self._get_new = True
        return self._d

    def _data(self):
        if not self._get_new:
            return 
        self.index += 1
        line = linecache.getline(str(self._path), self.index)
        if not line:
            self.index = 6
            self._data()
            # self._running = False
            return
        self._t, self._d = int(line[0:self.TIMELENGTH] ), line[self.TIMELENGTH:-1]
        self._get_new = False

    def running(self):
        return self._running
    
async def internal():
    global internal_connected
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
                    futures.append(websocket.send(msg))
                external_messages.clear()
                await asyncio.gather(*futures)
                await asyncio.sleep(0.1)
        except KeyboardInterrupt:
            return
        
    async with websockets.connect(f"ws://{HOST_IP}:{INTERNAL_PORT}") as websocket:
        print("Client created")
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
        # recorder = Recorder()#file_name="recordings/data.dat")
        try:
            async for message in websocket:
                # print(".. " , message , " ..")
                # if recorder.runtime() < 2e+11:
                #     recorder(message)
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

async def replay_loop():
    global external_messages
    replay = Replay()
    # while not internal_connected:
    #     await asyncio.sleep(0.1)
    while replay.running():
        if replay():
            d = replay.get()[2:-1].strip()
            d = bytes(d, 'utf-8').decode('unicode_escape').encode('latin1')
            external_messages.append(d)
            await asyncio.sleep(0.07)

async def replay():
    await asyncio.gather(
        internal(),
        replay_loop()
    )


if __name__ == "__main__":
    # asyncio.run(replay())
    asyncio.run(main())