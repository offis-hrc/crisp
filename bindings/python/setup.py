from setuptools import setup, find_packages


setup(
    name="VRSimBindings",
    version="1.0",
    packages=["VRSimBindings","VRSimBindings.messages"],
    install_requires=[
        "protobuf",
        "websocket-client"
    ]
)