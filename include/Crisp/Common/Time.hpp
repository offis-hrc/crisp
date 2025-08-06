#pragma once

#include <chrono>
#include <memory>
// #include "Crisp/Backbone/BackboneManager.hpp"
#include "Crisp/Common/Logging.hpp"
#include <atomic>
#include "Time.pb.h"

using namespace std::chrono;
using namespace vrsim::msgs;

using InternalModifieCallback = std::function<void(const std::string&, MsgPtr)>;

// TODO rework Time
struct Timer {

    Timer() {
        start_time = steady_clock::now();
    }

    // void initilize(std::shared_ptr<Backbone::BackboneManager> manager){
    //     // this->manager = manager;
    //     InternalModifieCallback timeCb = [&] (const std::string& endpoint, MsgPtr msg) {
    //         std::shared_ptr<Time> timeMsg = std::static_pointer_cast<Time>(msg);
    //         this->lastSimTime = timeMsg->time();
    //         if (this->startSimTime == 0) {
    //             this->startSimTime = this->lastSimTime;
    //         }
    //     };
    //     manager->connectInternalPhysics(-1,"Time", timeCb);

    //     std::function<void()> onConnect = [&](){
    //         Log::info("Timer", "Engine connected");
    //         this->connected = true;
    //     };

    //     std::function<void()> onDisconnect = [&](){
    //         Log::info("Timer", "Engine connected");
    //         this->connected = true;
    //     };

    //     manager->engineConnectedEvent().connect(onConnect);
    //     manager->engineDisconnectedEvent().connect(onDisconnect);

    // }

    static void SetTime(uint64_t t){
        std::shared_ptr<Timer> instance = Timer::Get();
        instance->lastSimTime = t;
        if (instance->startSimTime == 0) {
            instance->startSimTime = instance->lastSimTime;
        }
    }

    static const std::shared_ptr<Timer> Get() {
        static std::shared_ptr<Timer> instance = std::make_shared<Timer>();
        return instance;
    }

    // get time in microseconds
    static uint64_t time() {
        auto t = Timer::Get();
        if (t->connected){
            return t->lastSimTime;
        }
        else {
            auto now = std::chrono::steady_clock::now();
            return duration_cast<microseconds>(
                time_point_cast<microseconds>(now).time_since_epoch()
            ).count();
        }
    }

    // get time in microseconds
    static uint64_t dtime() {
        auto t = Timer::Get();
        if (t->connected){
            // std::cout << "Is connected\n\t" << t->lastSimTime << "\n\t"  << t->startSimTime << std::endl;
            return t->lastSimTime - t->startSimTime;
        }
        else {
            auto now = steady_clock::now();
            return duration_cast<microseconds>(now - t->start_time).count();
        }
    }

    static void reset() {
        Log::info("Timer", "resetting");
        auto t = Timer::Get();
        t->startSimTime = t->lastSimTime;
        t->start_time = steady_clock::now();
    }

    static void setStart(uint64_t start){
        auto t = Timer::Get();
        t->startSimTime = start;
    }

    std::atomic_bool connected = false;
private:

    // Sim Time handeling
    uint64_t lastSimTime;
    uint64_t startSimTime = 0;


    // System Time handeling
    steady_clock::time_point start_time;
};