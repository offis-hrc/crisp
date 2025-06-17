#pragma once

#include <thread>
#include <chrono>
#include <iostream>
#include <mutex>
#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "SubInterpreter.hpp"

#include <pybind11/embed.h>
#include <queue>

#define PYBIND11_NO_ASSERT_GIL_HELD_INCREF_DECREF

namespace py = pybind11;

namespace Backbone {

class PythonInterface : public BaseBackbone {
public:
    PythonInterface(std::shared_ptr<FileServer> fileServer) : BaseBackbone(fileServer) {};

    std::string getName() {return "Python ("+ this->file.string() +")";}

    void setFile(fs::path file) {this->file = file;}

    void initilize() override {
        if (!m_fileServer->exists(this->file)){
            this->log("File not found");
            return;
        }
        
        // try {
        //     // Import the script
        //     // script = py::module::import(this->file.c_str());
            
        //     sub_interpreter::thread_scope scope(interpreter.interp());

        //     std::string path = this->file.parent_path();
        //     std::stringstream ss;
        //     ss << "import sys" << std::endl;
        //     ss << "module_path = r\'" << path << "\'" << std::endl;
        //     ss << "if module_path not in sys.path:" << std::endl;
        //     ss << "    sys.path.append(module_path) " << std::endl;
    
        //     py::dict globals = py::globals();
        //     py::exec(ss.str(), globals, globals);
        //     std::string moduleName = this->file.stem();
        //     script = py::module::import(moduleName.c_str());
        //     json_module = py::module::import("json");


        //     std::string json_str = R"({"name": "Alice", "age": 25})";
        //     py::object py_dict = json_module.attr("loads")(json_str);
        //     py::print(py_dict);

        //     // PyEval_SaveThread();
            
        // } catch (const py::error_already_set &e) {
        //     std::cerr << "Python Error: " << e.what() << std::endl;
        // }
        // this->log("Initilized");
    }

    void start() override {
        InternalModifieCallback cb = [&] (const std::string& endpoint, MsgPtr msg) {
            if (!msg) {return;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(*msg,&output,options);

            mutex.lock();
            m_buffer.push({endpoint,output});
            mutex.unlock();

            return;
        };

        m_manager->connectInternalPhysics(this->getID(),"Scene/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Scene/Change",cb);
        m_manager->connectInternalPhysics(this->getID(),"Pose/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"PoseArray/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Right/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Hand/Left/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Skeleton/Get",cb);
        m_manager->connectInternalPhysics(this->getID(),"Collision/Update",cb);
        m_manager->connectInternalPhysics(this->getID(),"Collision/Started",cb);
        m_manager->connectInternalPhysics(this->getID(),"Collision/Ended",cb);
        m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Update",cb);
        m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Started",cb);
        m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Ended",cb);
        // this->workerThread = std::thread(&PythonInterface::worker, this);

    }

    void deinitilize() override {
        this->log("Stoping Worker");
        stopFlag=true;
        // workerThread.join();
    }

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

    // void 

    inline void _route(std::string endpoint, MsgPtr msg) {
        if (!msg) {return;}

        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        options.preserve_proto_field_names = true;
        std::string output;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);

        mutex.lock();
        m_buffer.push({endpoint,output});
        mutex.unlock();

        return;
    }

    struct PythonWorker {
        PythonInterface* interface;
        py::object json_module;
        py::object script;

        std::map<std::string,std::vector<py::function>> m_subs;

        PythonWorker(PythonInterface* interface) : interface(interface) {

            py::module_ m = py::module_::create_extension_module(
                "crisp", nullptr, new py::module_::module_def());
                
            m.def("subscribe", [this](std::string endpoint,  py::function callable) {
                return this->handleSubscription(endpoint, callable);
            });

            m.def("send", [this](std::string endpoint,  py::dict message) {
                return this->handleSend(endpoint, message);
            });

            py::module_::import("sys").attr("modules")["vrsim"] = m;

        } 
        
        void init() {
            try {
                std::string path = interface->file.parent_path().string();
                std::stringstream ss;
                ss << "import sys" << std::endl;
                ss << "module_path = r\'" << path << "\'" << std::endl;
                ss << "if module_path not in sys.path:" << std::endl;
                ss << "    sys.path.append(module_path) " << std::endl;
        
                // std::cout << ss.str() << std::endl;
    
                py::dict globals = py::globals();
                py::exec(
                    ss.str(), 
                    globals, 
                    globals);
                
                std::string moduleName = interface->file.stem().string();
                script = py::module_::import(moduleName.c_str());
                json_module = py::module_::import("json");
                

                script.attr("__file__") = path;
    
                
            } catch (const py::error_already_set &e) {
                std::cerr << "Python Error: " << e.what() << std::endl;
            }
        }

        void handleSubscription(std::string endpoint, py::function callable){
            m_subs[endpoint].push_back(callable);
        }

        void handleSend(std::string endpoint, py::dict message){
            // m_subs[endpoint].push_back(callable);
            // std::cout << "Sending ...\n";

            // py::print(message);
            std::string sdata = json_module.attr("dumps")(message).cast<std::string>();
            MsgPtr outMsg = WebSocketWrapper::JsonToMessage(endpoint, sdata);
            // std::cout << "As Msg \n" << outMsg->DebugString() << std::endl;
            interface->send(outMsg, endpoint);

        }

        void handleBuffer() {

            interface->mutex.lock();
            std::queue<std::pair<std::string,std::string>> tmp;
            std::swap( interface->m_buffer, tmp );
            interface->mutex.unlock();

            for (; !tmp.empty(); tmp.pop()){
                const std::pair<std::string,std::string>& msg = tmp.front();
                const auto iter = m_subs.find(msg.first);
                if (iter == m_subs.end()){continue;}
                // iter->second
                py::object json_data;
                try {
                    json_data = json_module.attr("loads")(msg.second);  // Safely load JSON
                } catch (const py::error_already_set &e) {
                    py::print("[JSON Error]", e.what());
                    return;
                }
                for (py::function& func : iter->second) {
                    func(json_data);
                }
            }

        }

    };

    friend class PythonWorker;

    void worker(PyInterpreterState* interp){
        sub_interpreter::thread_scope scope(interp);

        PythonWorker worker = PythonWorker(this);

        // PYBIND11_EMBEDDED_MODULE(vrsim, m) {
        // }

        worker.init();

        // std::cout << "Threaded scope init" << std::endl;

        // this->log("Initilized");

        while(!stopFlag){        
            
            if (stopFlag){break;}

            worker.handleBuffer();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));

        }
    }

private:

    // sub_interpreter* interpreter;

    std::mutex mutex;
    std::queue<std::pair<std::string,std::string>> m_buffer;
    // std::mutex external_mutex;
    // std::queue<std::pair<std::string,std::string>> m_external_buffer;

    // std::thread workerThread;
    std::atomic_bool stopFlag = false;

    fs::path file;
};

}