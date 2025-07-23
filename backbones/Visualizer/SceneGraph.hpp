#pragma once

#include <thread>         // std::thread
#include <mutex>          // std::mutex
#include <string>
#include <unordered_map>
#include "raylib.h"
#include "raymath.h"
#include "Model.pb.h"



struct SceneGraph {

    SceneGraph(){

    }

    // ~SceneGraph(){
    //     for (const auto& [name, model] : models) {
    //         // std::cout << "Drawing " << name << std::endl;
    //         // DrawModel(model, {0.0,0.0,0.0},1,WHITE);
    //         if (model.isModel){

    //         }
    //         else {
    //             // std::cout << "Drawing model " << name << std::endl;
    //             delete model.mesh;
    //         }
    //     }
    // }
    
    void updateScene(std::shared_ptr<vrsim::msgs::Scene> msg){
        std::lock_guard<std::mutex> lock(mutex);
        sceneMsg = msg;
        dirty = true;
        // for (const auto& modelMsg : msg->models()){
        //     consumeModelMsg(modelMsg);
        // }
        // mutex.unlock();
    }


    void draw() {
        std::lock_guard<std::mutex> lock(mutex);
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        for (const auto& [name, model] : models) {
            DrawModel(model, position, 1.0f, BLACK);
        }
    }

    void update() {
        std::lock_guard<std::mutex> lock(mutex);
        if (dirty) {
            for (const auto& modelMsg : sceneMsg->models()){
                consumeModelMsg(modelMsg);
            }
        }
    }

private:
    // struct M {
    //     Mesh* mesh;
    //     Material material;
    //     Matrix transform;

    //     bool isModel = false;
    //     Model model;

    // };
    std::unordered_map<std::string,Model> models;
    std::mutex mutex;


    void consumeModelMsg(const vrsim::msgs::ModelMsg& msg) {
        // std::cout << "Model "<<  msg.name() << std::endl;
        
        if (!msg.is_collision() && models.find(msg.name()) == models.end()){

            if (msg.has_box()) {
                consumeBox(msg);
            }

        }

        for (const auto& childModel : msg.models()){
            consumeModelMsg(childModel);
        }

    }

    void consumeMaterial(Material& material, const vrsim::msgs::MaterialMsg& msg) {
        
        Image checked = GenImageChecked(2, 2, 1, 1, RED, GREEN);
        Texture2D texture = LoadTextureFromImage(checked);
        UnloadImage(checked);


        material.maps[MATERIAL_MAP_DIFFUSE].texture = texture;
    }

    void consumePose(Matrix& transform, const vrsim::msgs::vector3& position, const vrsim::msgs::quaternion& orientation) {
        Quaternion q = { orientation.x(), orientation.y(), orientation.z(), orientation.w() };
        Vector3 t = { position.x(), position.y(), position.z() };

        Matrix rot = QuaternionToMatrix(q);
        Matrix correction = MatrixRotateX(DEG2RAD * -90.0f);
        Matrix fullRot = MatrixMultiply(correction, rot);

        transform = MatrixMultiply(MatrixTranslate(t.x, t.y, t.z), fullRot);
    }

    void consumePose(Matrix& transform, const vrsim::msgs::Pose& pose) {
        auto orientation = pose.orientation();
        auto position = pose.position();
        consumePose(transform, position, orientation);
    }

    void consumeBox(const vrsim::msgs::ModelMsg& msg) {
        // std::cout << "Adding box "<< msg.name() << std::endl; 
        float sx = msg.box().size().x();
        float sy = msg.box().size().y();
        float sz = msg.box().size().z(); 
        std::cout << "\t Box Size: " << sx << "|" << sy << "|" << sz << std::endl; 
        
        // M model; 
        Model model = LoadModelFromMesh(GenMeshCube(2.0f, 1.0f, 2.0f));
        consumeMaterial(model.materials[0], msg.material());


        
        models.emplace(msg.name(), model);
        
        
        // model.mesh = new Mesh{0}; 
        // *model.mesh = GenMeshCube(1.0,1.0,1.0);

        // UploadMesh(model.mesh, true);
        // consumePose(model.transform, msg.position(), msg.orientation());
        // model.material = LoadMaterialDefault();
        // Matrix m = model.transform;
        // std::cout << "[ " << m.m0  << ", " << m.m1  << ", " << m.m2  << ", " << m.m3  << " ]" << std::endl;
        // std::cout << "[ " << m.m4  << ", " << m.m5  << ", " << m.m6  << ", " << m.m7  << " ]" << std::endl;
        // std::cout << "[ " << m.m8  << ", " << m.m9  << ", " << m.m10 << ", " << m.m11 << " ]" << std::endl;
        // std::cout << "[ " << m.m12 << ", " << m.m13 << ", " << m.m14 << ", " << m.m15 << " ]" << std::endl;


    }

    void consumeCylinder(const vrsim::msgs::ModelMsg& msg) {
        std::cout << "Adding box " << std::endl; 
    }

    bool dirty = false;
    std::shared_ptr<vrsim::msgs::Scene> sceneMsg;

};
