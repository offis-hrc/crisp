class EventManager:
    internalSubscribers = {}
    externalSubscribers = {}
    msgBuffer = []

    @staticmethod
    def subscribe(endpoint, cb, internal = False):
        if internal:
            if not endpoint in EventManager.internalSubscribers:
                EventManager.internalSubscribers[endpoint] = []
            EventManager.internalSubscribers[endpoint].append(cb)
        else:
            if not endpoint in EventManager.externalSubscribers:
                EventManager.externalSubscribers[endpoint] = []
            EventManager.externalSubscribers[endpoint].append(cb)

    @staticmethod
    def send(endpoint, msg):
        EventManager.msgBuffer.append(msg)

