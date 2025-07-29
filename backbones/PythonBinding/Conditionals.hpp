#pragma once
#include <pybind11/embed.h>
#include <pybind11/subinterpreter.h>

#include <chrono>
#include <iostream>
#include <mutex>
#include "Crisp/Common/Time.hpp"
#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "Collision.pb.h"
#include "Crisp/Common/Utils.hpp"
#include "Crisp/Common/Logging.hpp"

namespace py = pybind11;

namespace Backbone {

class Conditional {
public:

    struct Active {
        uint64_t lastStart = 0;
        uint64_t lastEnd = 0;
        bool active = false;
        void start(){
            this->lastStart = Timer::time();
            active=true;
        }
        void end(){
            this->lastEnd = Timer::time();
            active=false;
        }
    };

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
            if (!active.active){
                this->on_start(args);
                active.start();    
            }
            this->on_update(args);
        }
        else if (this->active.active){
            this->on_end(args);
            this->active.end();

        }
    }

    py::object json_module;

    std::string name;
    Active active;
    bool registered = false;
    // Python interface  
    virtual void init() {};
    
    virtual bool condition(py::dict args){return true;}

    virtual void on_start(py::dict args) {};
    virtual void on_update(py::dict args) {};
    virtual void on_end(py::dict args) {};

    void setActive(bool value){
        if (value){this->active.start();}
        else{this->active.start();}
    }

    const py::subinterpreter* interp = nullptr;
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
                active.start();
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
                if (!active.active){
                    this->on_start(json_data);
                    active.start();    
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
            this->active.end();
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
                this->active.start();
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
                if (!active.active){
                    this->on_start(json_data);
                    active.start();    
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
            this->active.end();
        }
    }

};

class TimerConditional : public Conditional {

public:
    // in ms
    float timeout = 1;
    float frequency = 1000.0/60.0; // 60 Hz
    
    float startTime = 0;

    bool trackTotal = false;
    float timeRunning = 0;
    float totalTimeRunning = 0;

    void setRunning(bool val){running = val;}
    bool getRunning(){return (bool)running;}
    std::atomic_bool running{};
    
    void start() {
        // active.start();
        running = true;
        startTime = static_cast<float>(Timer::time()) * 1e-3;
        timeRunning = 0;
        // Log::info("Python","Starting thread");
        this->on_start(py::dict());
        mThread = std::thread(&TimerConditional::thread_update,this);
    }
    
    void end() {
        // Log::info("Python","Endiong thread");
        // active.end();
        running = false;
        mThread.join();
        this->on_end(py::dict());
    }

    void reset() {
        timeRunning = 0;
        totalTimeRunning = 0;
    }
    
    virtual void on_timeout(){};

private:

    py::dict empty_dict = py::dict();

    void thread_update() {
        // Log::info("Python","IN thread");
        lastTime = startTime;
        while (running){
            // std::cout << "1-";
            // if (!active){
            //     std::this_thread::sleep_for(std::chrono::milliseconds((int)frequency));
            //     continue;
            // }

            // break the thread if the condition is no longer fullfilled ?
            // if (!condition(py::dict())){
            //     this->end();
            // }

            float currentTime = static_cast<float>(Timer::time()) * 1e-3;
            // std::cout << "2-";
            timeRunning += currentTime - lastTime;
            totalTimeRunning += currentTime - lastTime;
            lastTime = currentTime;
            // std::cout << timeRunning << " >= " << timeout << " == " << std::to_string(timeRunning >= timeout) << std::endl;; 
            {
                py::subinterpreter_scoped_activate guard(*interp);
                this->on_update(empty_dict);
            }
            if (timeRunning >= timeout || (trackTotal && totalTimeRunning >= timeout)) {
                {
                    // Log::info("Conditional","Timeout");
                    py::subinterpreter_scoped_activate guard(*interp);
                    this->on_timeout();
                    // active.end();
                    running = false;
                }
            }
            if (!running){
                // Log::info("Conditional","clean thread stop");
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds((int)frequency));
        }
        
    }

    float lastTime = 0;
    std::thread mThread{};
    

};

class BooleanConditional : public Conditional {
public:
    enum BoolType {
        AND,
        OR,
        XOR,
    };


    // TODO add grace period in ms
    BoolType boolType = AND;

    Conditional* condition1;
    Conditional* condition2;
    
    std::atomic_bool running;

    BooleanConditional(){
        running = true;
        mThread = std::thread(&BooleanConditional::thread_update,this);
    }
    ~BooleanConditional(){
        running = false;
    }

    void setCond1(Conditional* cond){this->condition1 = cond;}
    Conditional* getCond1(){return this->condition1;}
    void setCond2(Conditional* cond){this->condition2 = cond;}
    Conditional* getCond2(){return this->condition2;}

    void setType(std::string symbol){
        if (symbol == "&&" || symbol == "AND" || symbol == "and") {
            boolType = AND;
        }
        else if (symbol == "||" || symbol == "OR" || symbol == "or") {
            boolType = OR;
        }
        else if (symbol == "^" || symbol == "XOR" || symbol == "xor") {
            boolType = XOR;
        }
        else{
            boolType = AND;
        }
    }
    std::string getType(){
        switch(boolType) {
            case AND:
                return "AND";
            case OR:
                return "OR";
            case XOR:
                return "XOR";
            default:
                return "";
        }
    }

private:

    void thread_update(){

        while (running){
            if (interp && condition1 && condition2){
                py::subinterpreter_scoped_activate guard(*interp);
                // std::cout << "\t> "<<condition1<<"  "<<condition1->active.active << "\n\t> "<<condition2<<"  "<<condition2->active.active << std::endl;

                switch(boolType) {
                    case AND:
                        
                        if ((condition1->active.active && condition2->active.active) && condition(py::dict())){
                            if (!this->active.active){
                                this->active.start();
                                this->on_start(py::dict());

                            }
                            this->on_update(py::dict());
                        }
                        else if(this->active.active){
                            this->active.end();
                            this->on_end(py::dict());
                        }

                        break;
                    case OR:
                        if (
                            (condition1->active.active || condition2->active.active) 
                            && condition(py::dict())
                            ) {

                            if (!this->active.active){
                                this->active.start();
                                this->on_start(py::dict());

                            }
                            this->on_update(py::dict());
                        }
                        else if(this->active.active){
                            this->active.end();
                            this->on_end(py::dict());
                        }
                        break;
                    case XOR:
                        if (
                            ((condition1->active.active && !condition2->active.active)|| (!condition1->active.active && condition2->active.active) )
                            && condition(py::dict())
                            ) {

                            if (!this->active.active){
                                this->active.start();
                                this->on_start(py::dict());

                            }
                            this->on_update(py::dict());
                        }
                        else if(this->active.active){
                            this->active.end();
                            this->on_end(py::dict());
                        }
                        break;
                    default:
                        break;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    std::thread mThread{};
};

template<typename BaseConditional = Conditional>
class ConditionalTrampoline : public BaseConditional {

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

class TimerTrampoline : public ConditionalTrampoline<TimerConditional> {
    using ConditionalTrampoline<TimerConditional>::ConditionalTrampoline;

    void on_timeout() override {
        PYBIND11_OVERRIDE(
            void, /* Return type */
            TimerConditional,      /* Parent class */
            on_timeout,          /* Name of function in C++ (must match Python name) */
        );
    }
};

}