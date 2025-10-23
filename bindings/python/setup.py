from setuptools import setup, find_packages


setup(
    name="CrispBindings",
    version="1.0",
    packages=["CrispBindings","CrispBindings.messages"],
    install_requires=[
        "protobuf",
        "websocket-client"
    ]
)