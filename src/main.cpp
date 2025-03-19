#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#include <iostream>
#include <atomic>
#include <bits/stdc++.h>

// #include <nlohmann/json.hpp>
#include <memory>
#include <chrono>

#include "Backbone/Backbone.hpp"

#if defined(GAZEBO_INSTALLED)
#include "GazeboClassicInterface.hpp"
#endif

#if defined(MUJOCO_INSTALLED)
#include "MuJoCoInterface.hpp"
#endif

#if defined(GZSIM_INSTALLED)
#include "GZSimInterface.hpp"
#endif

#if defined(PYTHON_INSTALLED)
#include "PythonInterface.hpp"
#include <pybind11/embed.h>
#endif

#include "Websocket/WebSocketWrapper.hpp"
#include "Backbone/BackboneManager.hpp"
#include "FileServer/FileServer.hpp"

#include <unistd.h>
#include <stdio.h>
#include <signal.h>

struct Settings {
    int port = 8000;
    std::string interface = "mujoco";
    std::vector<std::string> pythonScripts;
};

volatile sig_atomic_t stop;
void inthand(int signum) {
    std::cout << "stoping" << std::endl;
    stop = 1;
}

int main(int argc, char *argv[])
{

    // ------------------------
    // Load config
    // ------------------------
    Settings settings;
    for (int i = 0; i < argc; ++i) {
        std::string argument = argv[i];
        if (argument.rfind("--interface", 0) == 0){
            std::string interface = argv[i+1];//argument.substr(12);
            std::cout << "Interface: " << interface << std::endl;

            transform(interface.begin(), interface.end(), interface.begin(),
                        ::tolower);

            settings.interface = interface;
        }
        if (argument.rfind("--port", 0) == 0){
            int port = std::stoi(argument.substr(6));
            settings.port = port;
            std::cout << "Port: " << port << std::endl;
        }
    }




    // ------------------------
    // Initilize Components
    // ------------------------
    std::shared_ptr<WebSocketWrapper> socket = std::make_shared<WebSocketWrapper>(settings.port);
    socket->start();

    std::shared_ptr<FileServer> fileServer = std::make_shared<FileServer>(socket);


    std::shared_ptr<Backbone::BackboneManager> backboneManager = std::make_shared<Backbone::BackboneManager>(socket,fileServer);

    // TODO switch backend
    std::shared_ptr<Backbone::Backbone> server;
    if (settings.interface == "gazeboclassic") {
        #if defined(GAZEBO_INSTALLED)
            server = std::make_shared<Backbone::GazeboClassicInterface>(fileServer);
        #else
            std::cerr << "GazeboClassic not installed\n";
            return EXIT_FAILURE;
        #endif
    }
    
    if (settings.interface == "mujoco") {
        #if defined(MUJOCO_INSTALLED)
            server = std::make_shared<Backbone::MuJoCoInterface>(fileServer);
        #else
            std::cerr << "MuJoCo not installed\n";
            return EXIT_FAILURE;
        #endif
    }

    if (settings.interface == "gzsim") {
        #if defined(GZSIM_INSTALLED)
            server = std::make_shared<Backbone::GZSimInterface>(fileServer);
        #else
            std::cerr << "GZ-Sim not installed\n";
            return EXIT_FAILURE;
        #endif 
    }

    settings.pythonScripts = {"example.py"};

    #if defined(PYTHON_INSTALLED)
        pybind11::scoped_interpreter guard;
    #endif

    if (!settings.pythonScripts.empty()) {
        #if defined(PYTHON_INSTALLED)
            for (auto script : settings.pythonScripts) {
                std::cout << "Starting python script "<< script << std::endl;
                std::shared_ptr<Backbone::PythonInterface> pythonInterface = std::make_shared<Backbone::PythonInterface>(fileServer);
                pythonInterface->setFile(script);
                backboneManager->registerBackbone(pythonInterface);
            }    
        
        // server = std::make_shared<Backbone::GZSimInterface>(fileServer);
        #else
            std::cerr << "Python API not installed\n";
            return EXIT_FAILURE;
        #endif 
    }

    if (!server){
        std::cerr << "No Physics Backbone initilized\n";
        return EXIT_FAILURE;
    }

    std::cout << "== Registering Physics server == " << std::endl;

    backboneManager->registerBackbone(server);
    backboneManager->start();

    // server->initilize();


    // #if INTEGRATE_ROS
    //     std::shared_ptr<RosInterface::Interface> ros = std::make_shared<RosInterface::Interface>(socket,fileServer);
    // #endif

    // ------------------------
    // Run program
    // ------------------------
    
    // main loop to keep everything running

    signal(SIGINT, inthand);

    while (!stop)
    {
        // socket->update();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    std::cout << "Deinitilizing interpreter" << std::endl;

    #if defined(PYTHON_INSTALLED)
        pybind11::finalize_interpreter();
    #endif

    // server->deinitilize();
    backboneManager->deinitilize();

    // server->stop();
    // gazebo::client::shutdown();

    return 0;
}
