from .messages import *
import websocket
import threading
import asyncio


class VRSimWebSocket():
    URL = "localhost"
    PORT = 8008

    buffer = []

    def __init__(self, url = "localhost", port= 8008) -> None:
        self.URL = url
        self.PORT = port
        self.isConnected = False
        # self.URI = f"ws://{self.URL}:{self.PORT}"

    def enableTrace(self, b):
        websocket.enableTrace(b)

    def connect(self):
        self.ws = websocket.WebSocketApp(
            "ws://localhost:8008",
             on_open=self._on_open, 
             on_message=self._on_message, 
             on_close=self._on_close,
             on_error = self._on_error)
        self.thread = threading.Thread(target=self.run)
        self.thread.start()       

    def run(self):
        self.ws.run_forever(reconnect=1)

    def _on_error(self, ws, error):
        print("ERROR\n",error)

    def _on_open(self, ws):
        print("connection established")
        self.isConnected = True

    # count = 0
    def _on_message(self, ws ,message):
        msg = Router()
        msg.ParseFromString(message)
        # print("message received ", self.callbacks[msg.endpoint])
        for cb in self.callbacks[msg.endpoint]:
            cb(msg)
    
    def _on_close(self, ws, close_status_code, close_msg):
        print("CONNECTIO CLOSED")
        print(close_status_code)
        print(close_msg)
        print("---------------------")

    def stopThread(self):
        self.server.join()

    # check for fragment duplicates/pre allocate array, than replace indice of fragment
    buffer = {}
    def _file_callback(self,fileMsg):
        if fileMsg.name in self.buffer:
            self.buffer[fileMsg.name].append(fileMsg.chunk)
        else:
            self.buffer[fileMsg.name] = [fileMsg.chunk]
        print
        if fileMsg.current_fragment == fileMsg.total_fragments:
            # with open()...
            print("file received")
            del self.buffer[fileMsg.name]

        print("getting data for file ", fileMsg.name, f" [{fileMsg.current_fragment}|{fileMsg.total_fragments}] -> {fileMsg.chunk_size/1024.0/1024.0}")
        # print(fileMsg.chunk)
    
    def requestFile(self,name):
        self.subscribe("File/Get", self._file_callback)
        
        fileRequest = Request()
        fileRequest.id = 77
        fileRequest.type = "File"
        fileRequest.ask = name
        self.send("Request",fileRequest)

    def configure(self,config):
        for key,value in config.items():
            config[key] = str(value)
        configMsg = Config(configuration = config)
        # for key,value in config.items():
        # configMsg.configuration = config
        self.send("Config", configMsg)
        pass

    vrMode = False
    def setVRMode(self,mode=True):
        if self.vrMode == mode:
            return
        self.vrMode = mode
        emptyRequest = Request()
        endpoint = "VR/Enter" if mode else "VR/Exit"
        self.send(endpoint, emptyRequest)

    callbacks = {}
    def subscribe(self, endpoint, callback):
        if endpoint in self.callbacks:
            self.callbacks[endpoint].append(converterDecorator(callback, endpoint))
        else:
            self.callbacks[endpoint] = [converterDecorator(callback, endpoint)]

        subRequest = Request()
        subRequest.id = 99
        subRequest.type = "Subscribe"
        subRequest.ask = endpoint
        self.send("Request",subRequest)

    msgBuffer = []
    def send(self,topic, message):
        msg = Router()
        msg.endpoint = topic
        msg.data = message.SerializeToString()
        if not self.isConnected:
            self.msgBuffer.append(msg)
            return
        else:
            for msg in self.msgBuffer:
                try:
                    self.ws.send(msg.SerializeToString(),0x2)
                except:
                    self.connect()
        
        try:
            self.ws.send(msg.SerializeToString(),0x2)
        except:
            self.connect()

def converterDecorator(func, endpoint):
    if endpoint == "Scene/Get":
        convertTo = Scene()
    elif endpoint == "Pose/Get":
        convertTo = Pose()
    if endpoint == "PoseArray/Get":
        convertTo = PoseArray()
    elif endpoint == "Skeleton/Get":
        convertTo = SkeletonPose()
    elif endpoint == "File/Get":
        convertTo = File()
    def wrapper(message):
        convertTo.ParseFromString(message.data)
        func(convertTo)
    return wrapper