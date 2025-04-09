#pragma once

#include <thread>
#include <chrono>
#include <iostream>
#include <mutex>
#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include "Backbone/Backbone.hpp"

#include <pybind11/embed.h>

#define PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF

namespace py = pybind11;

namespace Backbone {

class PythonInterface : public Backbone {
public:
    PythonInterface(std::shared_ptr<FileServer> fileServer) : Backbone(fileServer) {};

    std::string getName() {return "Python ("+ this->file.string() +")";}

    void setFile(fs::path file) {this->file = file;}

    void initilize() override {
        if (!m_fileServer->exists(this->file)){
            this->log("File not found");
            return;
        }
        
        try {
            // Import the script
            // script = py::module::import(this->file.c_str());
            
            // py::scoped_interpreter ;
            
            py::gil_scoped_acquire acquire;

            std::string path = this->file.parent_path();

            std::stringstream ss;
            ss << "import sys" << std::endl;
            ss << "module_path = r\'" << path << "\'" << std::endl;
            ss << "if module_path not in sys.path:" << std::endl;
            ss << "    sys.path.append(module_path) " << std::endl;
    
            py::dict globals = py::globals();
            py::exec(ss.str(), globals, globals);

            std::string moduleName = this->file.stem();
            script = py::module::import(moduleName.c_str());
            json_module = py::module::import("json");

            
            // std::string json_str = R"({"name": "Alice", "age": 25})";
            // py::object py_dict = json_module.attr("loads")(json_str);
        } catch (const py::error_already_set &e) {
            std::cerr << "Python Error: " << e.what() << std::endl;
        }
        this->log("Initilized");
    }

    void start() override {
        InternalModifieCallback cb = [&] (const std::string& endpoint, MsgPtr msg) {
            if (!msg) {return;}

            google::protobuf::util::JsonOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(*msg,&output,options);

            m_internal_buffer.push({endpoint,output});

            // // std::cout << "Has Event Manager" << std::endl;
            // // std::cout << "=== Python ===\n" << endpoint << std::endl;
            // std::cout << "Before gil mutex" << std::endl;
            // gil_mutex.lock();
            // std::cout << "Tring to acquire" << std::endl;
            // py::gil_scoped_acquire acquire;
            // std::cout << "Has acquire" << std::endl;

            // if (!py::hasattr(script,"EventManager")) {return;}
            // auto manager = script.attr("EventManager");
            // auto subs = manager.attr("internalSubscribers");
            // // std::cout << "Got List" << std::endl;
            // if (!subs.contains(endpoint.c_str())) {return;}
            // // std::cout << "Got Subscriber" << std::endl;
            // google::protobuf::util::JsonOptions options;
            // options.always_print_primitive_fields = true;
            // options.preserve_proto_field_names = true;
            // std::string output;
            // google::protobuf::util::MessageToJsonString(*msg,&output,options);

            // py::list l = subs[endpoint.c_str()];
            // py::object json_data;
            // try {
            //     json_data = json_module.attr("loads")(output);  // Safely load JSON
            // } catch (const py::error_already_set &e) {
            //     py::print("[JSON Error]", e.what());
            //     return;
            // }

            
            
            // for (py::handle func : l) {
            //     try {
            //         if (!func || func.is_none()) {
            //             py::print("[Error] Subscriber is None/null.");
            //             continue;
            //         }
            //         func(json_data);  // Call the Python function
            //     } catch (const py::error_already_set &e) {
            //         std::string prefix = "[" + this->file.string() + "]";
            //         py::print(prefix, e.what());
            //     }
            // }
            // gil_mutex.unlock();
            // py::gil_scoped_release release;
        };

        m_manager->connectInternalPhysics(this->getID(),"Scene/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Pose/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"PoseArray/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Right/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Left/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Skeleton/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Collision/Get",cb);

        this->workerThread = std::thread(&PythonInterface::worker, this);

    }

    void deinitilize() override {stopFlag=true;}

    bool isConnected()  override {return true;}


    void log(std::string line) {
        std::cout << "["<<this->file<<"] " << line << std::endl;
    }

    // Endpoint [VR/Enter]
    void userEnterVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg) override {
        this->_route("VR/Enter", msg);
    };
    // Endpoint [VR/Exit]
    void userExitVRCallback(UserConfigPtr config, std::shared_ptr<Request> msg) override {
        this->_route("VR/Exit", msg);
    };

    // functions to set Poses of a model in the Simulation
    // Endpoint [Pose/Set]
    void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg) override {
        this->_route("Pose/Set", msg);
    };

    // Endpoint [PoseArray/Set]
    void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("PoseArray/Set", msg);
    };

    // (optional) setting of Skeleton Poses in the Simulation
    // Enpoint [Skeleton/Set]
    void setSkeletonPose(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) override {
        this->_route("Skeleton/Set", msg);
    };

    // (optional) ability to create a model in the simulation
    // Endpoint [Factory/Create]
    void createModelCallback(UserConfigPtr user, std::shared_ptr<Model> msg) override {
        this->_route("Factory/Create", msg);
    };

    // Enpoint [Hand/Set]
    void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) override {
        // std::cout << "Hand/Set" << std::endl;
        this->_route("Hand/Set", msg);
    };

    // Endpoint [Body/Set] decraped
    void setBodyStateCallback(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("Body/Set", msg);
    };

    // Endpoint [Physics/Joint/Create]
    void createJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("Physics/Joint/Create", msg);
    };

    // Endpoint [Physics/Joint/Destroy]
    void destroyJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("Physics/Joint/Destroy", msg);
    };

    void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("Request", msg);
    };

    inline void _route(std::string endpoint, MsgPtr msg) {
        // std::cout << "-> _route" << std::endl;
        // std::cout << "Before gil mutex" << std::endl;
        // gil_mutex.lock();
        // std::cout << "Tring to acquire" << std::endl;
        // py::gil_scoped_acquire acquire;
        // std::cout << "Has acquire" << std::endl;
        
        // // std::cout << "---> _route" << std::endl;
        // if (!py::hasattr(script,"EventManager")) {return;}
        // auto manager = script.attr("EventManager");
        // if (!py::hasattr(manager,"externalSubscribers")) {return;}
        // auto subs = manager.attr("externalSubscribers");
        // if (!subs.contains(endpoint.c_str())) {return;}
        // google::protobuf::util::JsonOptions options;
        // options.always_print_primitive_fields = true;
        // std::string output;

        // if (msg == nullptr){
        //     this->log("nullptr Msg in _route on " + endpoint);
        //     return;
        // }

        // google::protobuf::util::MessageToJsonString(*msg,&output,options);
        
        // py::list l = subs[endpoint.c_str()];
        
        
        // // py::gil_scoped_acquire gil;
        // py::object json_data;
        // try {
        //     json_data = json_module.attr("loads")(output);  // Safely load JSON
        // } catch (const py::error_already_set &e) {
        //     py::print("[JSON Error]", e.what());
        //     return;
        // }
        
        // for (auto func : l) {
        //     try {
        //         auto ret = func(json_data);
        //     } catch(const pybind11::error_already_set &e) {
        //         std::string prefix = "["+this->file.string()+"]";
        //         py::print(prefix,e);
        //     }
        // }

        // gil_mutex.unlock();
        // py::gil_scoped_release release;
        // subs[endpoint.c_str()](json_module.attr("loads")(output));
    }

    void worker(){
        while(!stopFlag){
            // std::cout << "In worker" << std::endl;
            // py::gil_scoped_acquire acquire;
            // std::cout << "GIL accuired" << std::endl;
            
            if (!py::hasattr(script,"EventManager")) {return;}
            auto manager = script.attr("EventManager");
            if (!py::hasattr(manager,"internalSubscribers")) {return;}
            auto subs = manager.attr("internalSubscribers");
            
            for (; !m_internal_buffer.empty(); m_internal_buffer.pop()){
                const std::pair<std::string,std::string>& msg = m_internal_buffer.front();
                std::cout << msg.first << ' ';
                if (!subs.contains(msg.first.c_str())) {return;}
                
                py::object json_data;
                try {
                    json_data = json_module.attr("loads")(msg.second);  // Safely load JSON
                } catch (const py::error_already_set &e) {
                    py::print("[JSON Error]", e.what());
                    return;
                }



        
        // for (auto func : l) {
        //     try {
        //         auto ret = func(json_data);
        //     } catch(const pybind11::error_already_set &e) {
        //         std::string prefix = "["+this->file.string()+"]";
        //         py::print(prefix,e);
        //     }
        // }

            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

private:



    std::queue<std::pair<std::string,std::string>> m_internal_buffer;


    std::thread workerThread;
    std::atomic_bool stopFlag = false;
    std::mutex mutex;

    fs::path file;

    py::object json_module;
    py::object script;

};

}