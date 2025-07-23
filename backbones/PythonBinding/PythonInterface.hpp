#pragma once

#include <thread>
#include <chrono>
#include <iostream>
#include <mutex>
#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "SubInterpreter.hpp"

#include "Conditionals.hpp"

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
    }

    void start() override {
        InternalModifieCallback cb = [&] (const std::string& endpoint, MsgPtr msg) {
            if (!msg) {return;}

            // google::protobuf::util::JsonPrintOptions options;
            // options.always_print_primitive_fields = true;
            // options.preserve_proto_field_names = true;
            // std::string output;
            // google::protobuf::util::MessageToJsonString(*msg,&output,options);

            mutex.lock();
            m_buffer.push({endpoint,msg});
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
    void createModelCallback(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) override {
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

        // google::protobuf::util::JsonPrintOptions options;
        // options.always_print_primitive_fields = true;
        // options.preserve_proto_field_names = true;
        // std::string output;
        // google::protobuf::util::MessageToJsonString(*msg,&output,options);

        mutex.lock();
        m_buffer.push({endpoint,msg});
        mutex.unlock();

        return;
    }

    struct PythonWorker {
        PythonInterface* interface;
        py::object json_module;
        py::object script;

        std::map<std::string,std::vector<py::function>> m_subs;
        std::map<std::string,std::vector< std::function<void(MsgPtr)> >> m_internalSubs;

        PythonWorker(PythonInterface* interface) : interface(interface) {

            py::module_ m = py::module_::create_extension_module(
                "crisp", nullptr, new py::module_::module_def());
                
            m.def("subscribe", [this](std::string endpoint,  py::function callable) {
                return this->handleSubscription(endpoint, callable);
            });

            m.def("send", [this](std::string endpoint,  py::dict message) {
                return this->handleSend(endpoint, message);
            });

            py::class_<Conditional, ConditionalTrampoling<Conditional>>(m, "Conditional")
                .def(py::init<>())
                .def("init", &Conditional::init)
                .def("condition", &Conditional::condition)
                .def("on_start", &Conditional::on_start)
                .def("on_update", &Conditional::on_update)
                .def("on_end", &Conditional::on_end);

            py::class_<PositionConditonal, Conditional, ConditionalTrampoling<PositionConditonal>>(m, "PositionConditonal")
                .def(py::init<>())
                .def("init", &PositionConditonal::init)
                .def("condition", &PositionConditonal::condition)
                .def("on_start", &PositionConditonal::on_start)
                .def("on_update", &PositionConditonal::on_update)
                .def("on_end", &PositionConditonal::on_end)
                .def_readwrite("model", &PositionConditonal::model);

            py::class_<CollisionConditional, Conditional, ConditionalTrampoling<CollisionConditional>>(m, "CollisionConditional")
                .def(py::init<>())
                .def("init", &CollisionConditional::init)
                .def("condition", &CollisionConditional::condition)
                .def("on_start", &CollisionConditional::on_start)
                .def("on_update", &CollisionConditional::on_update)
                .def("on_end", &CollisionConditional::on_end)
                .def_readwrite("model", &CollisionConditional::model)
                .def_readwrite("model2", &CollisionConditional::model2);

            py::class_<CollisionAvgConditional, Conditional, ConditionalTrampoling<CollisionAvgConditional>>(m, "CollisionAvgConditional")
                .def(py::init<>())
                .def("init", &CollisionAvgConditional::init)
                .def("condition", &CollisionAvgConditional::condition)
                .def("on_start", &CollisionAvgConditional::on_start)
                .def("on_update", &CollisionAvgConditional::on_update)
                .def("on_end", &CollisionAvgConditional::on_end)
                .def_readwrite("model", &CollisionAvgConditional::model)
                .def_readwrite("model2", &CollisionAvgConditional::model2);

            m.def("register", [this](std::string name,  Conditional* cond) {
                this->registerConditional(cond);
            });

            py::module_::import("sys").attr("modules")["crisp"] = m;

        } 
        
        void registerConditional(Conditional* cond){
            // cond->internal_init(this);
            for (auto& pair : cond->tmp_subs){
                m_internalSubs[pair.first].push_back(std::move(pair.second));
            }
            // cond->tmp_subs.clear();
            cond->init();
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
            std::queue<std::pair<std::string,MsgPtr>> tmp;
            std::swap( interface->m_buffer, tmp );
            interface->mutex.unlock();

            for (; !tmp.empty(); tmp.pop()){
                const std::pair<std::string,MsgPtr>& msg = tmp.front();
                
                const auto iterInternal = m_internalSubs.find(msg.first);
                if (iterInternal != m_internalSubs.end()){
                    for (auto& func : iterInternal->second) {
                        func(msg.second);
                    }
                }
                const auto iter = m_subs.find(msg.first);
                if (iter != m_subs.end()){
                    py::object json_data;
                    try {

                        google::protobuf::util::JsonPrintOptions options;
                        options.always_print_primitive_fields = true;
                        options.preserve_proto_field_names = true;
                        std::string output;
                        google::protobuf::util::MessageToJsonString(*msg.second,&output,options);


                        json_data = json_module.attr("loads")(output);  // Safely load JSON
                    } catch (const py::error_already_set &e) {
                        py::print("[JSON Error]", e.what());
                        return;
                    }
                    for (py::function& func : iter->second) {
                        func(json_data);
                    }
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

    // Internal representation of an entity
    // struct Node {

    // };

    std::mutex mutex;
    std::queue<std::pair<std::string,MsgPtr>> m_buffer;
    // std::mutex external_mutex;
    // std::queue<std::pair<std::string,std::string>> m_external_buffer;

    // std::thread workerThread;
    std::atomic_bool stopFlag = false;

    fs::path file;
};

}