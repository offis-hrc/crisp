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
#define PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF
#endif

#if defined(RECORDER_INSTALLED)
#include "Recorder.hpp"
#endif

#include "Websocket/WebSocketWrapper.hpp"
#include "Backbone/BackboneManager.hpp"
#include "FileServer/FileServer.hpp"

#include <unistd.h>
#include <stdio.h>
#include <signal.h>

#include <argparse/argparse.hpp>

struct Settings {
    std::string url = "0.0.0.0";
    int port = 8000;
    std::string engine = "mujoco";
    std::vector<std::string> rootPaths;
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

    argparse::ArgumentParser program("Crisp", "0.6");

    program.add_argument("-e", "--engine")
        .default_value(std::string("mujoco"))
        .required()
        .help("specify the physics engine")    
        .store_into(settings.engine);

    program.add_argument("-p","--port")
        .default_value(8000)
        .required()
        .help("specify the websocket port")    
        .store_into(settings.port);

    program.add_argument("-r","--root-path")
        .default_value<std::vector<std::string>>({})
        .append()
        .help("specify the relative (root) paths where files can be found")
        .store_into(settings.rootPaths);

    program.add_argument("-s","--python-script")
        .default_value<std::vector<std::string>>({})
        .append()
        .help("specify a python backbone")
        .store_into(settings.pythonScripts);


    try {
        program.parse_args(argc, argv);    // Example: ./main --color orange
    }
    catch (const std::exception& err) {
        std::cerr << err.what() << std::endl;
        std::cerr << program;
        std::exit(1);
    }

    // settings.rootPaths = program.get<std::vector<std::string>>("--paths");

// .append().store_into(settings.rootPaths);


    std::cout << "== Settings ==" << std::endl;

    std::cout << "Port: " << settings.port << std::endl;
    std::cout << "Engine: " << settings.engine << std::endl;
    std::cout << "Paths:" << std::endl;
    for (auto s : settings.rootPaths){
        std::cout << "\t> " << s << std::endl;
    }
    std::cout << "Python Scripts:" << std::endl;
    for (auto s : settings.pythonScripts){
        std::cout << "\t> " << s << std::endl;
    }                    
                    
    





    // ------------------------
    // Initilize Components
    // ------------------------
    std::shared_ptr<WebSocketWrapper> socket = std::make_shared<WebSocketWrapper>(settings.port);
    socket->start();
    
    std::shared_ptr<FileServer> fileServer = std::make_shared<FileServer>(socket);
    for (auto s : settings.rootPaths){
        fileServer->addPath(s);
    }
    std::shared_ptr<Backbone::BackboneManager> backboneManager = std::make_shared<Backbone::BackboneManager>(socket,fileServer);

    // TODO switch backend
    std::shared_ptr<Backbone::Backbone> server;
    if (settings.engine == "gazeboclassic") {
        #if defined(GAZEBO_INSTALLED)
            server = std::make_shared<Backbone::GazeboClassicInterface>(fileServer);
        #else
            std::cerr << "GazeboClassic not installed\n";
            return EXIT_FAILURE;
        #endif
    }
    
    if (settings.engine == "mujoco") {
        #if defined(MUJOCO_INSTALLED)
            server = std::make_shared<Backbone::MuJoCoInterface>(fileServer);
        #else
            std::cerr << "MuJoCo not installed\n";
            return EXIT_FAILURE;
        #endif
    }

    if (settings.engine == "gzsim") {
        #if defined(GZSIM_INSTALLED)
            server = std::make_shared<Backbone::GZSimInterface>(fileServer);
        #else
            std::cerr << "GZ-Sim not installed\n";
            return EXIT_FAILURE;
        #endif 
    }

    // settings.pythonScripts = {"example.py"};

    #if defined(PYTHON_INSTALLED)
        pybind11::scoped_interpreter guard;
        std::vector<sub_interpreter*> pythonInterpreters;
        std::vector<std::thread> pythonThreads;
    #endif

    if (!settings.pythonScripts.empty()) {
        #if defined(PYTHON_INSTALLED)
            for (auto script : settings.pythonScripts) {
                fs::path path = fileServer->findFile(script);
                if (!path.has_filename()) {
                    std::cout << "No filename for python path " << path << std::endl;
                    continue;
                }
                std::cout << "Starting python script "<< path << std::endl;
                std::shared_ptr<Backbone::PythonInterface> pythonInterface = std::make_shared<Backbone::PythonInterface>(fileServer);
                pythonInterface->setFile(path);
                backboneManager->registerBackbone(pythonInterface);

                pythonInterpreters.push_back(new sub_interpreter());

                pythonThreads.push_back(
                    std::move(
                        std::thread(
                            &Backbone::PythonInterface::worker, 
                            pythonInterface.get(), 
                            pythonInterpreters.back()->interp()
                        )
                    )
                );
            }    
        
        // server = std::make_shared<Backbone::GZSimInterface>(fileServer);
        #else
            std::cerr << "Python API not installed\n";
            return EXIT_FAILURE;
        #endif 
    }

    #if defined(PYTHON_INSTALLED)
        enable_threads_scope t;
    #endif

    if (true){
        #if defined(RECORDER_INSTALLED)
        std::shared_ptr<Backbone::Recorder> recorder = std::make_shared<Backbone::Recorder>(fileServer);
        
        fs::path path = fileServer->tryCreatePath("./../senario_recording2.bin");
        recorder->setFile(path);
        recorder->setMode(Backbone::Recorder::REPLAY);
        // recorder->setMode(Backbone::Recorder::RECORD_BOTH);
        backboneManager->registerBackbone(recorder);
        
        #else
            std::cerr << "Recorder not installed\n";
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

    #if defined(PYTHON_INSTALLED)
        for (std::thread& t : pythonThreads) {
            t.join();
        }
        for (sub_interpreter* ptr: pythonInterpreters){
            delete ptr;
        }
        pythonInterpreters.clear();
    #endif

    // server->stop();
    // gazebo::client::shutdown();

    return 0;
}
