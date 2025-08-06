#pragma once

#include <thread>
#include <chrono>
#include <iostream>
#include <mutex>
#include "Crisp/Common/Time.hpp"
#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "SubInterpreter.hpp"

#include "Conditionals.hpp"

#include <pybind11/embed.h>
#include <pybind11/subinterpreter.h>

#include <queue>

namespace py = pybind11;

namespace Backbone {

class PythonInterface : public BaseBackbone {
public:
    PythonInterface(std::shared_ptr<FileServer> fileServer , std::shared_ptr<WebSocketWrapper> socket) : BaseBackbone(fileServer, socket) {};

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

        // REPLACE
        // m_manager->connectInternalPhysics(this->getID(),"Scene/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Scene/Change",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Pose/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"PoseArray/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Hand/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Hand/Right/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Hand/Left/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Skeleton/Get",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Collision/Update",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Collision/Started",cb);
        // m_manager->connectInternalPhysics(this->getID(),"Collision/Ended",cb);
        // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Update",cb);
        // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Started",cb);
        // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Ended",cb);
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

    void receive_VR_Enter(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("VR/Enter", msg);
    }
    void receive_VR_Exit(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("VR/Exit", msg);
    }
    void receive_Pose_Set(UserConfigPtr user, std::shared_ptr<Pose> msg) override {
        this->_route("Pose/Set", msg);
    }
    void receive_PoseArray_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("PoseArray/Set", msg);
    }
    void receive_Skeleton_Set(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) override {
        this->_route("Skeleton/Set", msg);
    }
    void receive_Factory_Create(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) override {
        this->_route("Factory/Create", msg);
    }
    void receive_Hand_Set(UserConfigPtr user, std::shared_ptr<HandState> msg) override {
        this->_route("Hand/Set", msg);
    }
    void receive_Body_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("Body/Set", msg);
    }
    
    void receive_Time(UserConfigPtr user, std::shared_ptr<Time> msg)  override {
        this->_route("Time", msg);
    }
    void receive_Scene_Get(UserConfigPtr user, std::shared_ptr<Scene> msg)  override {
        this->_route("Scene/Get", msg);
    }
    void receive_Pose_Get(UserConfigPtr user, std::shared_ptr<Pose> msg)  override {
        this->_route("Pose/Get", msg);
    }
    void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg)  override {
        this->_route("PoseArray/Get", msg);
    }
    void receive_Hand_Get(UserConfigPtr user, std::shared_ptr<HandStateArray> msg)  override {
        this->_route("Hand/Get", msg);
    }
    void receive_Hand_Left_Get(UserConfigPtr user, std::shared_ptr<HandState> msg)  override {
        this->_route("Hand/Left/Get", msg);
    }
    void receive_Hand_Right_Get(UserConfigPtr user, std::shared_ptr<HandState> msg)  override {
        this->_route("Hand/Right/Get", msg);
    }
    void receive_Skeleton_Get(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg)  override {
        this->_route("Skeleton/Get", msg);
    }
    void receive_Collision_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/Started", msg);
    }
    void receive_Collision_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/Update", msg);
    }
    void receive_Collision_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/End", msg);
    }
    void receive_CollisionAvg_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/Started", msg);
    }
    void receive_CollisionAvg_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/Update", msg);
    }
    void receive_CollisionAvg_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/End", msg);
    }

    inline void _route(std::string endpoint, MsgPtr msg) {
        if (!msg) {return;}
        mutex.lock();
        m_buffer.push({endpoint,msg});
        mutex.unlock();

        return;
    }


    struct PythonWorker {
        PythonInterface* interface;
        const py::subinterpreter* interp;

        py::object json_module;
        py::object script;

        std::map<std::string,std::vector<py::function>> m_subs;
        std::map<std::string,std::vector< std::function<void(MsgPtr)> >> m_internalSubs;

        PythonWorker(PythonInterface* interface, const py::subinterpreter* interp) : interface(interface), interp(interp) {
            py::subinterpreter_scoped_activate guard(*interp);

            
            
            py::module_ m = py::module_::create_extension_module(
                "crisp", nullptr, new py::module_::module_def());

            m.def("subscribe", [this](std::string endpoint,  py::function callable) {
                return this->handleSubscription(endpoint, callable);
            });

            m.def("send", [this](std::string endpoint,  py::dict message) {
                return this->handleSend(endpoint, message);
            });

            m.def("time", [this](){return Timer::time();});
            m.def("dtime", [this](){return Timer::dtime();});

            py::class_<Conditional, ConditionalTrampoline<Conditional>>(m, "Conditional")
                .def(py::init<>())
                .def("setActive", &Conditional::setActive)
                .def_readwrite("name", &Conditional::name)
                .def("init", &Conditional::init)
                .def("condition", &Conditional::condition)
                .def("on_start", &Conditional::on_start)
                .def("on_update", &Conditional::on_update)
                .def("on_end", &Conditional::on_end);

            py::class_<PositionConditonal, Conditional, ConditionalTrampoline<PositionConditonal>>(m, "PositionConditonal")
                .def(py::init<>())
                .def("init", &PositionConditonal::init)
                .def("condition", &PositionConditonal::condition)
                .def("on_start", &PositionConditonal::on_start)
                .def("on_update", &PositionConditonal::on_update)
                .def("on_end", &PositionConditonal::on_end)
                .def_readwrite("model", &PositionConditonal::model);

            py::class_<CollisionConditional, Conditional, ConditionalTrampoline<CollisionConditional>>(m, "CollisionConditional")
                .def(py::init<>())
                .def("init", &CollisionConditional::init)
                .def("condition", &CollisionConditional::condition)
                .def("on_start", &CollisionConditional::on_start)
                .def("on_update", &CollisionConditional::on_update)
                .def("on_end", &CollisionConditional::on_end)
                .def_readwrite("model", &CollisionConditional::model)
                .def_readwrite("model2", &CollisionConditional::model2);

            py::class_<CollisionAvgConditional, Conditional, ConditionalTrampoline<CollisionAvgConditional>>(m, "CollisionAvgConditional")
                .def(py::init<>())
                .def("init", &CollisionAvgConditional::init)
                .def("condition", &CollisionAvgConditional::condition)
                .def("on_start", &CollisionAvgConditional::on_start)
                .def("on_update", &CollisionAvgConditional::on_update)
                .def("on_end", &CollisionAvgConditional::on_end)
                .def_readwrite("model", &CollisionAvgConditional::model)
                .def_readwrite("model2", &CollisionAvgConditional::model2);

            py::class_<TimerConditional, Conditional, TimerTrampoline>(m, "TimerConditional")
                .def(py::init<>())
                .def("init", &TimerConditional::init)
                .def("condition", &TimerConditional::condition)
                .def("on_start", &TimerConditional::on_start)
                .def("on_update", &TimerConditional::on_update)
                .def("on_end", &TimerConditional::on_end)
                .def("on_timeout", &TimerConditional::on_timeout)

                .def("start", &TimerConditional::start)
                .def("end", &TimerConditional::end)
                .def("reset", &TimerConditional::reset)

                .def_readwrite("timeout", &TimerConditional::timeout)
                .def_readwrite("frequency", &TimerConditional::frequency)
                .def_readwrite("trackTotal", &TimerConditional::trackTotal)
                .def_readwrite("timeRunning", &TimerConditional::timeRunning)
                .def_readwrite("totalTimeRunning", &TimerConditional::totalTimeRunning)
                .def_property("running", &TimerConditional::getRunning, &TimerConditional::setRunning);

            py::class_<BooleanConditional, Conditional, ConditionalTrampoline<BooleanConditional>>(m, "BooleanConditional")
                .def(py::init<>())
                .def("init", &BooleanConditional::init)
                .def("condition", &BooleanConditional::condition)
                .def("on_start", &BooleanConditional::on_start)
                .def("on_update", &BooleanConditional::on_update)
                .def("on_end", &BooleanConditional::on_end)
                .def_property("boolType", &BooleanConditional::getType, &BooleanConditional::setType)
                .def_property("condition1", &BooleanConditional::getCond1, &BooleanConditional::setCond1)
                .def_property("condition2", &BooleanConditional::getCond2, &BooleanConditional::setCond2);

            m.def("register", [this](std::string name,  Conditional* cond) {
                cond->name = name;
                this->registerConditional(cond);
            });

            py::module_::import("sys").attr("modules")["crisp"] = m;

        } 
        
        void registerConditional(Conditional* cond){
            if (cond->registered){return;}
            for (auto& pair : cond->tmp_subs){
                m_internalSubs[pair.first].push_back(std::move(pair.second));
            }
            cond->registered = true;
            cond->interp = this->interp;
            cond->init();
        }

        void init() {
            try {
                py::subinterpreter_scoped_activate guard(*interp);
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

            py::subinterpreter_scoped_activate guard(*interp);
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

    void worker(const py::subinterpreter* sub){//PyInterpreterState* interp){
        
        // sub_interpreter::thread_scope scope(interp);
            
        // py::subinterpreter sub = py::subinterpreter::create();
        
        // py::subinterpreter_scoped_activate guard(*sub);
        PythonWorker worker = PythonWorker(this, sub);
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

    // py::subinterpreter sub;

    std::mutex mutex;
    std::queue<std::pair<std::string,MsgPtr>> m_buffer;
    // std::mutex external_mutex;
    // std::queue<std::pair<std::string,std::string>> m_external_buffer;

    // std::thread workerThread;
    std::atomic_bool stopFlag = false;

    fs::path file;
};

}