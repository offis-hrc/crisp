#define NOMINMAX

#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#include <iostream>
#include <atomic>
// #include <bits/stdc++.h>

// #include <nlohmann/json.hpp>
#include <memory>
#include <chrono>

#include "Crisp/Backbone/Backbone.hpp"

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
#include <pybind11/subinterpreter.h>
// #define PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF
#endif

#if defined(RECORDER_INSTALLED)
#include "Recorder.hpp"
#endif

#if defined(VISUALIZER_INSTALLED)
#include "Vizualizer.hpp"
#endif

#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/BackboneManager.hpp"
#include "Crisp/FileServer/FileServer.hpp"

#include "Crisp/Common/Logging.hpp"
#include "Crisp/Common/Time.hpp"


// #include <unistd.h>
#include <stdio.h>
#include <signal.h>

#include <argparse/argparse.hpp>

struct Settings {
    // This can be set to false if the program is started in a special way
    // for example with --replay-info it only dumps info for a replay file but does
    // not start
    bool shouldStart = true;
    
    std::string url = "0.0.0.0";
    int port = 8000;
    std::string engine = "mujoco";
    std::vector<std::string> rootPaths;
    std::vector<std::string> pythonScripts;
    int recorderMode = -1;
    std::string recorderFile = "";
    std::string replay_info = "";
    
};

volatile sig_atomic_t stop;
void inthand(int signum) {
    LOG_INFO("Stopping");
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

    auto &group = program.add_mutually_exclusive_group();
    group.add_argument("--record")
        .help("start recording all messages to the file --record 'file_to_record_to.bin'");
    group.add_argument("--record-engine")
        .help("start recording only engine messages to the file --record-engine 'file_to_record_to.bin'");    
    group.add_argument("--record-client")
        .help("start recording only client messages to the file --record-client 'file_to_record_to.bin'");    

    group.add_argument("--replay")
        .help("start replaying message file --replay 'file_to_record_to.bin'");    

    program.add_argument("--replay-info")
        .default_value(std::string(""))
        .help("dump information on a recorded message file")
        .store_into(settings.replay_info);

    try {
        program.parse_args(argc, argv);    // Example: ./main --color orange
    }
    catch (const std::exception& err) {
        std::cerr << err.what() << std::endl;
        std::cerr << program;
        std::exit(1);
    }

    if (!settings.replay_info.empty()) {
        settings.shouldStart = false;
    }

    // Parse the Recorder mode based on the --record-... argument
        // REPLAY,         //=0
        // RECORD_ENGINE,  //=1
        // RECORD_CLIENT,  //=2
        // RECORD_BOTH,    //=3

    if (auto fn = program.present("--record")) {
        settings.recorderFile = *fn;
        settings.recorderMode = 3;
    }
    else if (auto fn = program.present("--record-engine")) {
        settings.recorderFile = *fn;
        settings.recorderMode = 1;
    }
    else if (auto fn = program.present("--record-client")) {
        settings.recorderFile = *fn;
        settings.recorderMode = 2;
    }
    else if (auto fn = program.present("--replay")) {
        settings.recorderFile = *fn;
        settings.recorderMode = 0;

    }

    if (!settings.shouldStart) {
        // std::cout << "Shouldnt start exit early" << std::endl;
        // std::cout << "\t" << settings.replay_info<< std::endl; 
        if (!settings.replay_info.empty()) {

            std::shared_ptr<FileServer> fileServer = std::make_shared<FileServer>(nullptr);

            fs::path path = fileServer->findFile(settings.replay_info);
            if (path.empty()){
                std::cerr << "[WARNING] file " << settings.replay_info << " cant be found" << std::endl;
                exit(1);
            }
            #if defined(RECORDER_INSTALLED)            
                Backbone::Recorder::dumpInfo(settings.replay_info);
            #endif
            exit(0);
        }
        exit(0);
    }

    std::stringstream ss;

    ss << "\n==== Settings ====\n";
    ss << "Port: " << settings.port << "\n";
    ss << "Engine: " << settings.engine << "\n";

    if (!settings.rootPaths.empty()) {
        ss << "Paths:\n";
        for (const auto& s : settings.rootPaths) {
            ss << "\t> " << s << "\n";
        }
    }

    if (!settings.pythonScripts.empty()) {
        ss << "Python Scripts:\n";
        for (const auto& s : settings.pythonScripts) {
            ss << "\t> " << s << "\n";
        }
    }

    if (settings.recorderMode == -1) {
        ss << "Recoding: /\n";
    }
    else if (settings.recorderMode == 0) {
        ss << "Replaying: " << settings.recorderFile << "\n";
    }
    else {
        std::string mode = "BOTH";
        if (settings.recorderMode == 1) { mode = "ENGINE"; }
        if (settings.recorderMode == 2) { mode = "CLIENT"; }
        ss << "Recording [" << mode << "]: " << settings.recorderFile << "\n";
    }

    ss << "==================";

    LOG_INFO(ss.str());

    // std::cout << "==== Settings ====" << std::endl;
    // std::cout << "Port: " << settings.port << std::endl;
    // std::cout << "Engine: " << settings.engine << std::endl;
    // if (!settings.rootPaths.empty()) {
    //     std::cout << "Paths:" << std::endl;
    //     for (auto s : settings.rootPaths){
    //         std::cout << "\t> " << s << std::endl;
    //     }
    // }
    // if (!settings.pythonScripts.empty()) {
    //     std::cout << "Python Scripts:" << std::endl;
    //     for (auto s : settings.pythonScripts){
    //         std::cout << "\t> " << s << std::endl;
    //     }    
    // }

    // if (settings.recorderMode == -1) {
    //     std::cout << "Recoding: /" << std::endl;
    // }
    // else if (settings.recorderMode == 0){
    //     std::cout << "Replaying: " << settings.recorderFile << std::endl;
    // }
    // else {
    //     std::string mode = "BOTH";
    //     if (settings.recorderMode == 1) {mode = "ENGINE";}
    //     if (settings.recorderMode == 2) {mode = "CLIENT";}
    //     std::cout << "Recording ["<<mode<<"]: " << settings.recorderFile << std::endl;
    // }
    // std::cout << "==================" << std::endl;



    // ------------------------
    // Initilize Main Components 
    // ------------------------
    std::shared_ptr<WebSocketWrapper> socket = std::make_shared<WebSocketWrapper>(settings.port);
    socket->start();
    
    std::shared_ptr<FileServer> fileServer = std::make_shared<FileServer>(socket);
    for (auto s : settings.rootPaths){
        fileServer->addPath(s);
    }
    std::shared_ptr<Backbone::BackboneManager> backboneManager = std::make_shared<Backbone::BackboneManager>(socket,fileServer);

    

    std::shared_ptr<Backbone::BaseBackbone> server;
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


    #if defined(PYTHON_INSTALLED)
        py::scoped_interpreter main_interp;
        std::vector<std::thread> pythonThreads;
        // pybind11::scoped_interpreter guard;
        std::vector<py::subinterpreter > pythonInterpreters;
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

                pythonInterpreters.push_back(py::subinterpreter::create());

                pythonThreads.push_back(
                    std::move(
                        // std::thread([pythonInterface]() {
                        //         pythonInterface->worker();
                        //     }
                        std::thread([pythonInterface, interp = &pythonInterpreters.back()]() {
                                pythonInterface->worker(interp);
                            }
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
        // enable_threads_scope t;
    #endif

    if (settings.recorderMode >= 0){
        #if defined(RECORDER_INSTALLED)
        std::shared_ptr<Backbone::Recorder> recorder = std::make_shared<Backbone::Recorder>(fileServer);
        
        // fs::path path = fileServer->tryCreatePath(settings.recorderFile);
        // recorder->setMode(Backbone::Recorder::RECORD_BOTH);

        fs::path path;
        if (settings.recorderMode == 0) {
            path = fileServer->findFile(settings.recorderFile);
            if (path.empty()){
                std::cerr << "[WARNING] replay file " << settings.recorderFile << " cant be found" << std::endl;
                exit(1);
            }
        }
        else {
            path = fileServer->tryCreatePath(settings.recorderFile);
        }

        recorder->setFile(settings.recorderFile);
        recorder->setMode(
            static_cast<Backbone::Recorder::Mode>(settings.recorderMode)
        );
        backboneManager->registerBackbone(recorder);
        
        #else
            std::cerr << "Recorder not installed\n";
            return EXIT_FAILURE;
        #endif 
    }

    // Add vizualize to cmd
    if (false) {
        #if defined(VISUALIZER_INSTALLED)
        std::shared_ptr<Backbone::Visualizer> visualizer = std::make_shared<Backbone::Visualizer>(fileServer);
        backboneManager->registerBackbone(visualizer);
        
        #else
            std::cerr << "visualizer not installed\n";
            return EXIT_FAILURE;
        #endif 
    }


    if (!server){
        std::cerr << "No Physics Backbone initilized\n";
        return EXIT_FAILURE;
    }

    // std::cout << "== Registering Physics server == " << std::endl;

    backboneManager->registerBackbone(server);
    Timer::Get()->initilize(backboneManager);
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
    LOG_INFO("Deinitilizing interpreter");

    // #if defined(PYTHON_INSTALLED)
    //     pybind11::finalize_interpreter();
    // #endif

    // server->deinitilize();
    backboneManager->deinitilize();

    #if defined(PYTHON_INSTALLED)
        for (std::thread& t : pythonThreads) {
            t.join();
        }
        // for (sub_interpreter* ptr: pythonInterpreters){
        //     delete ptr;
        // }
        // pythonInterpreters.clear();
    #endif

    // server->stop();
    // gazebo::client::shutdown();

    return 0;
}
