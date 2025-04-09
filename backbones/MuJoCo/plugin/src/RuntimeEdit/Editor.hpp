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
        socket->endpointEvents["Scene/Change"].connect<&SceneEditor::onSceneChange>(this);


        

        // std::cout << "Editor running" << std::endl;

        vfs = new mjVFS();
        mj_defaultVFS(vfs);

        std::cout << "Editor started" << std::endl;

    }

    ~SceneEditor(){
        mj_deleteVFS(vfs);
    }

    void onSceneChange(RouterMessagePtr protobufMsg) {
        std::shared_ptr<Request> msg = std::make_shared<Request>();
        if (!msg->ParseFromString(protobufMsg->data())){return;}
        std::cout << "On Scene Change\n" << msg->DebugString() << std::endl; 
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