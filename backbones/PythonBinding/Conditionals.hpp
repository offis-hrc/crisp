#pragma once
#include <pybind11/embed.h>

#include <chrono>
#include <iostream>
#include <mutex>
#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "Collision.pb.h"
#include "Crisp/Common/Utils.hpp"

namespace py = pybind11;

namespace Backbone {

// using PythonWorker = PythonInterface::PythonWorker;
// class PythonInterface::PythonWorker;

class Conditional {
public:

    Conditional() {
        json_module = py::module_::import("json");
    }

    std::vector<std::pair<std::string, std::function<void(MsgPtr)>>> tmp_subs;
    template<typename T>
    void sub(const std::string& endpoint, void (T::*memberFunc)(MsgPtr),T* instance) {
        std::function<void(MsgPtr)> func = [instance, memberFunc](MsgPtr msg) {
            (instance->*memberFunc)(msg);
        };
        std::pair<std::string, std::function<void(MsgPtr)>> p = {endpoint,std::move(func)};
        tmp_subs.emplace_back(p);
    }


    void internal_update(py::dict args){
        if (condition(args)){
            if (!active){
                this->on_start(args);
                active = true;    
            }
            this->on_update(args);
        }
        else if (this->active){
            this->on_end(args);
            this->active = false;
        }
    }

    py::object json_module;

    bool active = false;

    // Python interface  
    virtual void init() {};
    
    virtual bool condition(py::dict args){return true;}

    virtual void on_start(py::dict args) {};
    virtual void on_update(py::dict args) {};
    virtual void on_end(py::dict args) {};

};

class PositionConditonal : public Conditional {
public:

    std::string model = "";

    PositionConditonal() {
        this->sub<PositionConditonal>("PoseArray/Get", &PositionConditonal::_poseArrayCb, this);
    }

    void _poseArrayCb(MsgPtr msg){
        auto array = std::static_pointer_cast<PoseArray>(msg);
        for (auto& pose : array->poses()){
            if (pose.name() == model){
                google::protobuf::util::JsonPrintOptions options;
                options.always_print_primitive_fields = true;
                options.preserve_proto_field_names = true;
                std::string output;
                google::protobuf::util::MessageToJsonString(pose,&output,options);
                py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
                internal_update(json_data);
            }
        }
    }
};

class CollisionConditional : public Conditional {

public:

    std::string model = "";
    std::string model2 = "";

    CollisionConditional() {
        this->sub<CollisionConditional>("Collision/Started", &CollisionConditional::_startCb, this);
        this->sub<CollisionConditional>("Collision/Update", &CollisionConditional::_updateCb, this);
        this->sub<CollisionConditional>("Collision/Ended", &CollisionConditional::_endCb, this);

    }

    void _startCb(MsgPtr msg){
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){
            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();
            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}
            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            if (condition(json_data)){
                this->on_start(json_data);
                this->active = true;
            }
        }
    }

    void _updateCb(MsgPtr msg){
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){

            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();
            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}
            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            
            if (condition(json_data)){
                if (!active){
                    this->on_start(json_data);
                    active = true;    
                }
                this->on_update(json_data);
            }
        }        

    }

    void _endCb(MsgPtr msg){
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){
            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();
            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}
            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            this->on_end(json_data);
            this->active = false;
        }
    }

};

class CollisionAvgConditional : public Conditional {

public:

    std::string model = "";
    std::string model2 = "";

    CollisionAvgConditional() {
        this->sub<CollisionAvgConditional>("CollisionAvg/Started", &CollisionAvgConditional::_startCb, this);
        this->sub<CollisionAvgConditional>("CollisionAvg/Update", &CollisionAvgConditional::_updateCb, this);
        this->sub<CollisionAvgConditional>("CollisionAvg/Ended", &CollisionAvgConditional::_endCb, this);
    }

    void _startCb(MsgPtr msg){
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){
            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();

            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}

            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            if (condition(json_data)){
                this->on_start(json_data);
                this->active = true;
            }
        }
    }

    void _updateCb(MsgPtr msg){

        // std::cout << "Update " << msg->DebugString() << std::endl;
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){

            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();
            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}
            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            
            if (condition(json_data)){
                if (!active){
                    this->on_start(json_data);
                    active = true;    
                }
                this->on_update(json_data);
            }
        }        

    }

    void _endCb(MsgPtr msg){
        // std::cout << "Ended " << msg->DebugString() << std::endl;
        auto array = std::static_pointer_cast<CollisionArray>(msg);
        for (auto& coll : array->collision()){
            const std::string& colN1 = coll.model1().name();
            const std::string& colN2 = coll.model2().name();
            if (!(domainCompare(colN1,model) || domainCompare(colN2,model))){continue;}
            if (!model2.empty() && !(domainCompare(colN1,model2 )|| domainCompare(colN2,model2))) {continue;}

            google::protobuf::util::JsonPrintOptions options;
            options.always_print_primitive_fields = true;
            options.preserve_proto_field_names = true;
            std::string output;
            google::protobuf::util::MessageToJsonString(coll,&output,options);
            py::dict json_data = json_module.attr("loads")(output);  // Safely load JSON
            this->on_end(json_data);
            this->active = false;
        }
    }

};


class TimerConditional : public Conditional {

    // in ms
    float timeout = 0;
    float freq = 1000.0/60.0; 
    
    typedef std::chrono::milliseconds Interval;
    typedef std::function<void(void)> Timeout;

    std::atomic_bool stop_flag;

    TimerConditional (){

    }

    void start() {
        
    }

    void thread_update() {

    }

private:
    std::thread mThread{};
    std::atomic_bool mRunning{};

};

class BooleanConditional : public Conditional {

};

template<typename BaseConditional = Conditional>
class ConditionalTrampoling : public BaseConditional {

    using BaseConditional::BaseConditional;


    void init() override {
        PYBIND11_OVERRIDE(
            void, /* Return type */
            BaseConditional,      /* Parent class */
            init          /* Name of function in C++ (must match Python name) */
        );
    };
    
    bool condition(py::dict args) override {
        PYBIND11_OVERRIDE(
            bool, /* Return type */
            BaseConditional,      /* Parent class */
            condition,          /* Name of function in C++ (must match Python name) */
            args      /* Argument(s) */
        );
    }

    void on_start(py::dict args) override {
        PYBIND11_OVERRIDE(
            void, /* Return type */
            BaseConditional,      /* Parent class */
            on_start,          /* Name of function in C++ (must match Python name) */
            args      /* Argument(s) */
        );
    };
    
    void on_update(py::dict args) override {
        PYBIND11_OVERRIDE(
            void, /* Return type */
            BaseConditional,      /* Parent class */
            on_update,          /* Name of function in C++ (must match Python name) */
            args      /* Argument(s) */
        );
    };
    
    void on_end(py::dict args) override {
        PYBIND11_OVERRIDE(
            void, /* Return type */
            BaseConditional,      /* Parent class */
            on_end,          /* Name of function in C++ (must match Python name) */
            args      /* Argument(s) */
        );
    };
};


}