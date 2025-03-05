#pragma once

#include <mujoco/mjmodel.h>
#include <mujoco/mjdata.h>
#include <mujoco/mjspec.h>
#include <mujoco/mujoco.h>
#include <iostream>

#include <regex>

#include "../Socket/Socket.hpp"
#include "../SceneTree/Node.hpp"
#include "../SceneTree/ConversionUtils.hpp"

#include "HandState.pb.h"
#include "Skeleton.pb.h"

class Body {
public:

    struct BodyInfo{
        bool isBody = false;
        std::string name
        int id;
    };

    static int isBody(std::string name){

        BodyInfo info;

        std::vector<std::string> tokens;
        size_t pos = 0;
        std::string token;
        std::string delimiter = "_";
        while ((pos = name.find(delimiter)) != std::string::npos) {
            token = name.substr(0, pos);
            tokens.push_back(token);
            name.erase(0, pos + delimiter.length());
        }
        tokens.push_back(name);

        if (tokens[0] != "vrsim"){
            return info;
        }

        if (tokens[2] != "body"){
            return info;
        }

        info.isBody = true;
        info.name = name;
        info.id = stoi(tokens[1]);

        return info;

        

    }
};