from EventManager import EventManager

def test_func(message):
    print("In test function")

EventManager.subscribe("Skeleton/Set", test_func)