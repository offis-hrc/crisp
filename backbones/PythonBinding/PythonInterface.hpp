#pragma once

#include <thread>
#include <chrono>
#include <iostream>

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include "Backbone/Backbone.hpp"

#include <pybind11/embed.h>

namespace py = pybind11;

namespace Backbone {

class PythonInterface : public Backbone {
public:
    PythonInterface(std::shared_ptr<FileServer> fileServer) : Backbone(fileServer) {};

    std::string getName() {return "Python ("+this->file+")";}

    void setFile(std::string file) {this->file = file;}

    void initilize() override {
        if (!m_fileServer->exists(this->file)){
            std::cout << "cant find file " << this->file << std::endl;
            return;
        }
        
        try {
            // Import the script
            // script = py::module::import(this->file.c_str());
            
            // py::scoped_interpreter ;
            
            std::string path = m_fileServer->findFile(this->file).parent_path();

            std::stringstream ss;
            ss << "import sys" << std::endl;
            ss << "module_path = r\'" << path << "\'" << std::endl;
            ss << "if module_path not in sys.path:" << std::endl;
            ss << "    sys.path.append(module_path) " << std::endl;
    
            py::dict globals = py::globals();
            py::exec(ss.str(), globals, globals);

            std::string moduleName = this->file.substr(0,this->file.length() - 3);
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
            try {
                if (!py::hasattr(script,"EventManager")) {return;}
                auto manager = script.attr("EventManager");
                auto subs = manager.attr("internalSubscribers");
                if (!subs.contains(endpoint.c_str())) {return;}
                google::protobuf::util::JsonOptions options;
                options.always_print_primitive_fields = true;
                std::string output;
                google::protobuf::util::MessageToJsonString(*msg,&output,options);
                auto ret = subs[endpoint.c_str()](json_module.attr("loads")(output));
                // if (ret)
            }
            catch (...) {
                return ;
            }
        };

        m_manager->connectInternalPhysics(this->getID(),"Scene/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Pose/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"PoseArray/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Right/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Left/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Skeleton/Get",cb);

    }

    void deinitilize() override {}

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
        if (!py::hasattr(script,"EventManager")) {return;}
        auto manager = script.attr("EventManager");
        auto subs = manager.attr("externalSubscribers");
        if (!subs.contains(endpoint.c_str())) {return;}
        google::protobuf::util::JsonOptions options;
        options.always_print_primitive_fields = true;
        std::string output;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
        subs[endpoint.c_str()](json_module.attr("loads")(output));
    }

private:
    std::string file;
    py::object json_module;
    py::object script;

};

}