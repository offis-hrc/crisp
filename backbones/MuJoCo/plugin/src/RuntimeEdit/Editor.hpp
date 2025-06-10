#pragma once

#include <mujoco/mjmodel.h>
#include <mujoco/mjdata.h>
#include <mujoco/mjspec.h>
#include <mujoco/mujoco.h>
#include <filesystem>
#include <iostream>

#include "../Socket/Socket.hpp"
#include "../SceneTree/SceneTree.hpp"
#include "../SceneTree/Node.hpp"

class SceneEditor {
public:
    SceneEditor(const mjModel* m, mjData* d, std::shared_ptr<websockets::Websocket> socket, std::shared_ptr<SceneTree> tree) : d(d), m(m), socket(socket), tree(tree){
        
        socket->endpointEvents["VR/Enter"].connect<&SceneEditor::onVREnter>(this);
        socket->endpointEvents["VR/Exit"].connect<&SceneEditor::onVRExit>(this);


        // - Scene/Change -> request style 
		// - Request id : What is supposed to be done
		// 	- 0 : Material change to (r,g,b,a)
        //  - 1 : Relative Material change to (r,g,b,a)
		// 	- 2 : Toggle Invisible (0,1)
		// - Type: 
        //      - Model name if geom than directly, if node than recursive for all children
		// - Ask: the modifier to apply
		// 	- 1/0
		// 	- (r,g,b,a)

        socket->endpointEvents["Scene/Change"].connect<&SceneEditor::onSceneChange>(this);
        

        // std::cout << "Editor running" << std::endl;

        // vfs = new mjVFS();
        // mj_defaultVFS(vfs);

        std::cout << "Editor started" << std::endl;

    }

    ~SceneEditor(){
        mj_deleteVFS(vfs);
    }

    void onSceneChange(RouterMessagePtr protobufMsg) {
        // std::cout << "On Scene Change prep" << std::endl;
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        if (!msg->ParseFromString(protobufMsg->data())){return;}
        // std::cout << "On Scene Change\n" << msg->DebugString() << std::endl; 
    
        std::pair<NodePtr,Geom*> obj = tree->findAny(msg->type());
        bool is_geom = true;
        if (obj.first != nullptr){
            is_geom = false;
        } else if (obj.second == nullptr) {
            std::cerr << "Request for model ["<<msg->type()<<"] cant be found" << std::endl;
            return;
        }

        switch (msg->id())
        {
        // direct color change
        case 0: {
            float rgba[4];
            if (!parseRGBA(msg->ask(), rgba)) {
                std::cerr << "Error parsing RGBA " << msg->ask()<< std::endl;
                return;
            }

            if (is_geom){
                changeColor(obj.second, rgba);
            }
            else {
                changeColorRecursive(obj.first, rgba);
            }

            // std::cout << "Changing material";
            break;
        }
        // relative color change
        case 1: {
            float rgba[4];
            if (!parseRGBA(msg->ask(), rgba)) {
                std::cerr << "Error parsing RGBA " << msg->ask()<< std::endl;
                return;
            }

            if (is_geom){
                changeColorRelative(obj.second, rgba);
            }
            else {
                changeColorRelativeRecursive(obj.first, rgba);
            }

            // std::cout << "Changing material relative";
            break;
        }
        case 2: {
            bool visible;
            if (!stringToBool(msg->ask(), visible)) {
                std::cerr << "Error parsing boolean int " << msg->ask() << std::endl;
                return;
            }

            if (is_geom){
                makeInvisible(obj.second, visible);
            }
            else {
                makeInvisibleRecursive(obj.first, visible);
            }

            // std::cout << "Trigger invisible" << std::endl;
            break;
        }
        default : 
            std::cerr << "unknown msg->id() = " << msg->id() << "  for scene change" << std::endl;
            break;
        }
    
    }

    void changeColorRecursive(std::shared_ptr<Node> node, float* rgba) {
        for (auto& geom : node->geoms){
            changeColor(&geom, rgba);
        }
        for (auto child : node->children){
            changeColorRecursive(child, rgba);
        }
    }

    void changeColor(const Geom* geom, float* rgba){
        if (geom->has_material){
            std::copy(
                rgba,rgba+3, 
                m->mat_rgba + geom->matid*4
            );
            // mju_copy4(m->mat_rgba + geom.matid*4, rgba);
        }
        else {
            std::copy(
                rgba,rgba+3, 
                m->geom_rgba + geom->geomid*4
            );
        }
        // stdcopy4(m->geom_rgba + geom.geomid * 4, rgba);
        // std::cout << "geom: " << geom.full_name << "\n\t" << geom.has_material << std::endl;
    }

    void changeColorRelativeRecursive(std::shared_ptr<Node> node, float* delta) {
        for (auto& geom : node->geoms){
            changeColorRelative(&geom, delta);
        }
        for (auto child : node->children){
            changeColorRelativeRecursive(child, delta);
        }
    }

    void changeColorRelative(const Geom* geom, float* delta) {
        if (geom->has_material){
            float rgba[4];
            std::copy(
                m->mat_rgba + geom->matid*4,
                m->mat_rgba + geom->matid*4 + 3,
                rgba 
            );

            // std::cout << "Color Before " << rgba[0] << "|" << rgba[1] << "|" << rgba[2] << "|" << rgba[3] << std::endl;

            rgba[0] += delta[0];
            if (rgba[0] <= 0) {rgba[0] = 0;};
            if (rgba[0] >= 1) {rgba[0] = 1;};
            rgba[1] += delta[1];
            if (rgba[1] <= 0) {rgba[1] = 0;};
            if (rgba[1] >= 1) {rgba[1] = 1;};
            rgba[2] += delta[2];
            if (rgba[2] <= 0) {rgba[2] = 0;};
            if (rgba[2] >= 1) {rgba[2] = 1;};
            rgba[3] += delta[3];
            if (rgba[3] <= 0) {rgba[3] = 0;};
            if (rgba[3] >= 1) {rgba[3] = 1;};
            std::copy(
                rgba,
                rgba + 3 ,
                m->mat_rgba + geom->matid * 4
            );
            // std::cout << "Color After " << rgba[0] << "|" << rgba[1] << "|" << rgba[2] << "|" << rgba[3] << std::endl;

        } 
        else {
            float rgba[4];
            std::copy(
                m->geom_rgba + geom->geomid*4,
                m->geom_rgba + geom->geomid*4 + 3,
                rgba 
            );
            // std::cout << geom.name << std::endl;
            // std::cout << "Color Before " << rgba[0] << "|" << rgba[1] << "|" << rgba[2] << "|" << rgba[3] << std::endl;
            rgba[0] += delta[0];
            if (rgba[0] <= 0) {rgba[0] = 0;};
            if (rgba[0] >= 1) {rgba[0] = 1;};
            rgba[1] += delta[1];
            if (rgba[1] <= 0) {rgba[1] = 0;};
            if (rgba[1] >= 1) {rgba[1] = 1;};
            rgba[2] += delta[2];
            if (rgba[2] <= 0) {rgba[2] = 0;};
            if (rgba[2] >= 1) {rgba[2] = 1;};
            rgba[3] += delta[3];
            if (rgba[3] <= 0) {rgba[3] = 0;};
            if (rgba[3] >= 1) {rgba[3] = 1;};
            std::copy(
                rgba,
                rgba + 3,
                m->geom_rgba + geom->geomid*4
            );
            // std::cout << "Color After " << rgba[0] << "|" << rgba[1] << "|" << rgba[2] << "|" << rgba[3] << std::endl;
        }
    }

    void makeInvisibleRecursive(std::shared_ptr<Node> node, bool visible) {
        for (auto& geom : node->geoms){
            makeInvisible(&geom, visible);
        }
        for (auto child : node->children){
            makeInvisibleRecursive(child, visible);
        }
    }

    void makeInvisible(const Geom* geom, bool visible){
        if (visible) {
            float* ptr = m->geom_rgba + geom->geomid*4 + 3;
            *ptr = 1.0f; 
            // (m->geom_rgba + geom.geomid*4 + 3) = 1
        }
        else {
            float* ptr = m->geom_rgba + geom->geomid*4 + 3;
            *ptr = 0.0f; 
            // (m->geom_rgba + geom.geomid*4 + 3) = 0
        }
    }

    bool parseRGBA(const std::string& input, float rgba[4] ){
        std::stringstream ss(input);
        std::string token;
        int i = 0;
    
        while (std::getline(ss, token, ',') && i < 4) {
            try {
                rgba[i] = std::stof(token);
                ++i;
            } catch (const std::exception&) {
                return false; // parsing failed
            }
        }
    
        return i == 4; // ensure we got exactly 4 components
    }

    bool stringToBool(const std::string& str, bool& result) {
        try {
            int val = std::stoi(str);
            result = val != 0;
            return true;
        } catch (const std::exception&) {
            return false; // invalid input
        }
    }

    // ============================
    // Logic for creating and destroing new objects
    void onVREnter(RouterMessagePtr protobufMsg){
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        if (!msg->ParseFromString(protobufMsg->data())){return;}
        // std::cout << msg->DebugString() << std::endl;
        // int id = std::stoi(msg->ask());
        // createUser(msg->ask());
    }

    void onVRExit(RouterMessagePtr protobufMsg){
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        if (!msg->ParseFromString(protobufMsg->data())){return;}
        // removeUser(msg->ask());
    }
    // ============================

    mjSpec* getSpecs() {
        std::array<char, 1000> error;
        mj_saveLastXML("tmp.xml", m, error.data(), error.size());

        mjSpec* spec = mj_parseXML("tmp.xml",NULL, error.data(), error.size());

        if (!std::filesystem::remove("tmp.xml")){
            std::cout << "error removed tmp file" << std::endl;
        }
        return spec;
    }

    bool is_number(const std::string& s)
    {
        std::string::const_iterator it = s.begin();
        while (it != s.end() && std::isdigit(*it)) ++it;
        return !s.empty() && it == s.end();
    }

    mjVFS* vfs;
    mjSpec* c_spec;

    std::shared_ptr<websockets::Websocket> socket;
    std::shared_ptr<SceneTree> tree;
    const mjModel* m; 
    mjData* d;

};