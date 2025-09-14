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

    ~SceneGraph(){deinit();}

    void deinit(){
        if (closed) {return;}
        for (const auto& [name, model] : models) {
            UnloadModel(model);
        }
        closed = true;
    }
    
    void onSceneMsg(std::shared_ptr<vrsim::msgs::Scene> msg){
        std::lock_guard<std::mutex> lock(mutex);
        sceneMsg = msg;
        dirtyScene = true;
    }

    void onPoseMsg(std::shared_ptr<vrsim::msgs::PoseArray> msg){
        std::lock_guard<std::mutex> lock(mutex);
        poseMsg = msg;
        dirtyPose = true;
    }

    void draw() {
        std::lock_guard<std::mutex> lock(mutex);
        std::cout << "Drawing " << std::this_thread::get_id() << std::endl;
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        for (const auto& [name, model] : models) {
            DrawModel(model, position, 1.0f, WHITE);
        }
    }

    void update() {
        std::lock_guard<std::mutex> lock(mutex);
        std::cout << "updating " << std::this_thread::get_id() << std::endl;
        if (dirtyScene) {
            for (const auto& modelMsg : sceneMsg->models()){
                consumeModelMsg(modelMsg);
            }
            dirtyScene = false;
        }
        if (dirtyPose){
            dirtyPose = false;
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

    // Consuming Geoms
    void consumeBox(const vrsim::msgs::ModelMsg& msg) {
        // std::cout << "Adding box "<< msg.name() << std::endl; 
        float sx = msg.box().size().x();
        float sy = msg.box().size().y();
        float sz = msg.box().size().z(); 
        std::cout << "\t Box Size: " << sx << "|" << sy << "|" << sz << std::endl; 
        

        float px = msg.position().x();
        float py = msg.position().y();
        float pz = msg.position().z();
        std::cout << "\t Box Pos " << px << "|" << py << "|" << pz << std::endl; 

        float qx = msg.orientation().x();
        float qy = msg.orientation().y();
        float qz = msg.orientation().z();  
        float qw = msg.orientation().w();  


        std::cout << "Loading " << std::this_thread::get_id() << std::endl;
        Model model = LoadModelFromMesh(GenMeshCube(2.0f, 1.0f, 2.0f));
        consumeMaterial(model.materials[0], msg.material());

        models.emplace(msg.name(), model);
    }

    void setTransform(Model& model, float x, float y, float z, float qx, float qy, float qz, float qw){
        Matrix translation = MatrixTranslate(x, y, z);
        Matrix rotation = QuaternionToMatrix({qx,qy,qz,qw});
        model.transform = MatrixMultiply(rotation, translation);
    }

    void consumeCylinder(const vrsim::msgs::ModelMsg& msg) {
        std::cout << "Adding box " << std::endl; 
    }

    bool closed = false;

    bool dirtyScene = false;
    std::shared_ptr<vrsim::msgs::Scene> sceneMsg;

    bool dirtyPose = false;
    std::shared_ptr<vrsim::msgs::PoseArray> poseMsg;
};
