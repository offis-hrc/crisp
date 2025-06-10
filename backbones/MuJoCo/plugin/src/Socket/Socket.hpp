#pragma once

#include <tiny_websockets/client.hpp>
#include <tiny_websockets/server.hpp>
#include <mujoco/mjdata.h>
#include <atomic>
#include <string>
#include <deque>

#include "Router.pb.h"
#include "Request.pb.h"

#include "rocket.hpp"

typedef std::shared_ptr<vrsim::msgs::Router> RouterMessagePtr;
typedef rocket::signal<void(RouterMessagePtr)> EventSignal;


namespace websockets {

class Websocket {
public:
    Websocket(mjData* d) : d(d) {
        socket.onMessage([this](WebsocketsClient&, WebsocketsMessage msg){
            this->onMessage(msg);
        });
    }
    Websocket(int port) : port(port){
        socket.onMessage([this](WebsocketsClient&, WebsocketsMessage msg){
            this->onMessage(msg);
        });
    }

    void setURL(std::string url){this->url = url;}
    void setPort(int port){this->port=port;}
    void connect(){
        try_connect = true;
        // FIXME, if it is in a docker use ws://vr2gazebo...
        // set this with the approprite plugin config

        std::cout << "Connecting to 'ws://"+this->url+":" + std::to_string(port) << "'" << std::endl;
        if (this->socket.connect("ws://"+this->url+":" + std::to_string(port))){
            std::cout << "Socket Connected" << std::endl;
            connected = true;
        }
        // std::cout << "After this " << std::endl;
    }

    void update() {

        // std::cout << "socker.update" << std::endl;

        // std::cout << "up" << std::endl;
        if (socket.available() ) {
            // std::cout << "Im available" << std::endl;
            try_reconect_counter = 0;
            socket.poll();
        }
        else {
            // change to time
            connected = false;
            try_reconect_counter++;
            if (try_connect && try_reconect_counter >= 100){
                this->connect();
                try_reconect_counter = 0;
            }
        }

        while (connected && queue.size() > 0){
            socket.sendBinary(queue.front());
            queue.pop_front();
        }
    } 


    void send(RouterMessagePtr message){

        // std::cout << "socker.send" << std::endl;

        mjtNum time = d->time;
        message->set_timestamp((uint64_t)(time * 1e+6));
        std::string data;
        message->SerializeToString(&data);
        queue.emplace_back(std::move(data));
        // socket.sendBinary(data);

        // std::string data
        // std::cout << "socker.send(end)" << std::endl;
    }

    void log(std::string message){
        std::shared_ptr<vrsim::msgs::Request> tmp_msg = std::make_shared<vrsim::msgs::Request>();
        tmp_msg->set_ask(message);
        std::string data;
        tmp_msg->SerializeToString(&data);    
        RouterMessagePtr payload = std::make_shared<vrsim::msgs::Router>();
        payload->set_data(data);
        payload->set_endpoint("Log");
        this->send(payload);
    }

    EventSignal generalEvent;
    std::map<std::string,EventSignal> endpointEvents;

private:

    mjData* d;

    WebsocketsClient socket;
    int port;
    std::string url;

    std::atomic_bool connected = false;

    bool try_connect = false;
    int try_reconect_counter;


    void onMessage(WebsocketsMessage message) {

        // std::cout << "socker.onMessage" << std::endl;

        RouterMessagePtr protobufMsg = std::make_shared<vrsim::msgs::Router>();
        if (!protobufMsg->ParseFromString(message.data())) {
            // std::cerr << "Error" << std::endl;
        }
        // std::cout << "Message on " << protobufMsg->endpoint() << std::endl;
        this->generalEvent(protobufMsg);
        auto iter = this->endpointEvents.find(protobufMsg->endpoint());
        if (iter != this->endpointEvents.end()){
            this->endpointEvents[protobufMsg->endpoint()](protobufMsg);
        }
    }

    template<typename MessageType, typename ClassType>
    static EventCallback createMessageSerializer(void (ClassType::*method)(std::shared_ptr<MessageType>), ClassType* instance) {
        return [method, instance](std::shared_ptr<vrsim::msgs::Router> msg) {
            std::shared_ptr<MessageType> data = std::make_shared<MessageType>();
            if (data->ParseFromString(msg->data())) {
                (instance->*method)(data);
            } else {
                std::cerr << "Failed to parse message data into the specified type." << std::endl;
            }
        };
    }

    std::deque<std::string> queue;
};

}