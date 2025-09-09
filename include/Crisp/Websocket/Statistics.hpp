#pragma once
#include <unordered_map>
#include <string>
#include <memory>

struct Statistics {

    static std::shared_ptr<Statistics> Instance(){
        static std::shared_ptr<Statistics> instance = std::make_shared<Statistics>();
        return instance;
    } 

    std::unordered_map<std::string,uint64_t> message_count;
    std::unordered_map<std::string,uint64_t> message_received;

};