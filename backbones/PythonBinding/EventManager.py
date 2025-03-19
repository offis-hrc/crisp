class EventManager:
    internalSubscribers = {}
    externalSubscribers = {}

    def subscribe(self,endpoint, cb, internal = False):
        if internal:
            self.internalSubscribers[endpoint] = cb
        else:
            self.externalSubscribers[endpoint] = cb


eventManager = EventManager() 