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

    // void debug(){
    //     std::cout << "Debug test" << std::endl;

    //     std::shared_ptr<Node> mush1 = tree->find("Mushroom3");

    //     if (!mush1) {std::cout << "mush1 not found " << std::endl;return;}
    //     std::cout << mush1->full_name << std::endl;

    //     float delta[4] = {-0.01f, -0.01f, -0.01f, 0};

    //     changeColorRelativeRecursive(mush1, delta);

    //     static int count = 0;
    //     static bool visible = false;
    //     count += 1;
    //     if (count == 4) {
    //         std::cout << "make visible " << visible << std::endl;
    //         std::shared_ptr<Node> mush2 = tree->find("Mushroom1");
    //         if (!mush2) {std::cout << "mush1 not found " << std::endl;return;}
    //         makeInvisibleRecursive(mush2, visible);
    //         visible = !visible;
    //         count = 0;
    //     }

    // }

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

    // void removeUser(const std::string id){
    //     std::cout << "Removing Hand ["<<id<<"]" << std::endl;
    //     mj_printModel(m, "test.txt");
    //     // std::string mocap_name_left = ;

    //     // mjString* mocap_name;
    //     // mjs_setString(mocap_name, ("vrsim_controller_left_mocap_" + id).c_str());


    //     // mjSpec* spec = getSpecs();
    //     // mjsDefault* def =  mjs_getSpecDefault(spec);

    //     // mjsBody* mocap_body = mjs_findBody(spec,mocap_name->c_str());
    //     // if (mocap_body) {
    //     //     std::cout << "Found body " << mocap_name << std::endl;
    //     // }
    //     // else{
    //     //     std::cout << "Didnt find body " << mocap_name << std::endl;
    //     // }

    // }

    // void createUser(const std::string id){

    //     std::cout << "Creating hand ["<<is_number(id)<<"]" << std::endl;

    //     // std::string *mocap_name = new std::string("vrsim_controller_left_mocap_" + std::to_string(id));


    //     mjSpec* spec = getSpecs();
        

    //     mjsBody* world = mjs_findBody(spec, "world"); 

    //     mjsDefault* def =  mjs_getSpecDefault(spec);
        
    //     std::vector<std::string> names = templateHandBodies("left");
    //     mjsBody *mocap_body = mjs_addBody(world, def);
    //     std::string *name = new std::string("Testbody");
        
    //     mjs_setString(mocap_body->name, name->c_str());


    //     mjModel* raw_m = const_cast<mjModel*>(m);

    //     try{
    //         int res = mj_recompile(spec, vfs, raw_m, this->d);
    //         if (res != 0){std::cout << "Error with recompiled model " << res << std::endl;}
    //     }
    //     catch (...) {
    //         std::cout << "Error in compiling" << std::endl;
    //     } 

    // };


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

    // void createHand(mjSpec *spec, mjsBody *world, std::string side){



    //     // mjsGeom* mocap_geom = mjs_addGeom(mocap_body, def);
    //     // mocap_geom->type = mjGEOM_SPHERE;                                    // set geom type
    //     // mocap_geom->size[0] = 0.1;
    //     // mocap_geom->rgba[0] = 1;
    //     // mocap_geom->rgba[3] = 0.5;
    //     // mocap_geom->contype = 0;
    //     // mocap_geom->conaffinity = 0;

    // }

    // std::vector<std::string> templateHandBodies(std::string side) {
    //     if (side != "left" && side != "right"){
    //         std::cerr << "addTemplateBodies got side that is neither left nor right" << std::endl;
    //         return {};
    //     }
    //     return {
    //         "vrsim_controller_"+side+"_mocap_",
    //         "vrsim_controller_"+side+"_collision_",
    //         "vrsim_grabpoint_"+side+"_",
    //         "vrsim_dummygrab_"+side+"_"
    //     };
    // }

    // std::vector<std::tuple<std::string,std::string,std::string,int>> templateEqualityBodies(std::string side) {
    //     if (side != "left" && side != "right"){
    //         std::cerr << "addTemplateBodies got side that is neither left nor right" << std::endl;
    //         return {};
    //     }
    //     return {
    //         {"vrsim_mocap_"+side+"_","vrsim_controller_"+side+"_mocap_","vrsim_controller_"+side+"_collision_",500},
    //         {"vrsim_grab_"+side+"_","vrsim_grabpoint_"+side+"_0","vrsim_dummygrab_"+side+"_0", 10}
    //     };
    // }

    // std::vector<std::string> removeTemplateBodies = {
    //     "vrsim_controller_left_mocap_",
    //     "vrsim_controller_left_collision_",
    //     "vrsim_grabpoint_left_",
    //     "vrsim_dummygrab_left_",
    //     "vrsim_controller_right_mocap_",
    //     "vrsim_controller_right_collision_",
    //     "vrsim_grabpoint_right_",
    //     "vrsim_dummygrab_right_"
    // };
    // std::vector<std::string> removeTemplateEqualities = {
    //     "vrsim_mocap_left_",
    //     "vrsim_grab_left_",
    //     "vrsim_mocap_right_",
    //     "vrsim_grab_right_"
    // };

    mjVFS* vfs;
    mjSpec* c_spec;

    std::shared_ptr<websockets::Websocket> socket;
    std::shared_ptr<SceneTree> tree;
    const mjModel* m; 
    mjData* d;

};