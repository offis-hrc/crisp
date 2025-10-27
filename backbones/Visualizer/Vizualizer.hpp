#pragma once

// #include "raygui.h"

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"

#include <map>
#include <atomic>
#include <thread>

#include <filesystem>

#include "Crisp/Backbone/Backbone.hpp"
#include "Crisp/Common/Logging.hpp"

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Collision.pb.h"
#include "Time.pb.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#define CAMERA_MOUSE_MOVE_SENSITIVITY 0.005f
#include "rcamera.h"

#include "raymath.h"

namespace fs = std::filesystem;

std::vector<std::string> splitName(const std::string& name) {
    std::vector<std::string> parts;
    size_t start = 0;
    size_t pos;

    const std::string delim = "::";
    while ((pos = name.find(delim, start)) != std::string::npos) {
        parts.push_back(name.substr(start, pos - start));
        start = pos + delim.length();
    }
    // Add the last segment
    parts.push_back(name.substr(start));

    return parts;
}

namespace Backbone {

typedef rocket::signal<void(RouterMessagePtr)> MujocoEventSignal;

class Visualizer : public BaseBackbone {
public:

    Visualizer(std::shared_ptr<FileServer> fileServer , std::shared_ptr<WebSocketWrapper> socket) : BaseBackbone(fileServer, socket){};

    std::string getName() override {return "Visualizer";}

    void initilize() override {}

    void start() override {
        running = true;
        renderThread = std::thread(&Visualizer::raylibWorker, this);
    }

    void deinitilize() override {
        if (running){
            running = false;

            // CloseWindow is thread-safe — calling it here forces Run() to exit
            CloseWindow();

            if (renderThread.joinable()) {
                renderThread.join();
            }
        }
    }

    bool isConnected()  override {
        return true;
    }

private:

    struct Transform {
        Matrix offset = MatrixIdentity();   // local transform relative to parent
        Model model = Model();  // cached global transform
    };

    bool closed = false;
    std::unordered_map<std::string,Transform> models;
    std::mutex mutex;

    bool dirtyScene = false;
    std::shared_ptr<vrsim::msgs::Scene> sceneMsg;

    bool dirtyPose = false;
    std::shared_ptr<vrsim::msgs::PoseArray> poseMsg;

    // =====================
    //  Managment Functions
    // =====================

    std::atomic_bool running;
    std::thread renderThread;
    void raylibWorker() {
        // Define the camera to look into our 3d world
        Camera camera = { { 5.0f, 5.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, 45.0f, 0 };
        // Model drawing position
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        InitWindow(400, 200, "raygui - controls test suite");
        
        SetTargetFPS(60);

        Vector3 target = {0, 0, 0};    // point camera orbits around
        float distance = 10.0f;        // initial distance from target
        float yaw = 0.0f;              // horizontal rotation
        float pitch = 0.0f;            // vertical rotation
        const float SENSITIVITY = 0.003f;
        const float ZOOM_SPEED = 5.0f;
        bool showMessageBox = false;

        while (!WindowShouldClose() && running)
        {


            this->update();
            
            // Update Camera
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                Vector2 mousePositionDelta = GetMouseDelta();
                CameraYaw(&camera, -mousePositionDelta.x*CAMERA_MOUSE_MOVE_SENSITIVITY, true);
                CameraPitch(&camera, -mousePositionDelta.y*CAMERA_MOUSE_MOVE_SENSITIVITY, true, true, false);
            }


            // --- WASD movement ---
            Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
            Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));

            if (IsKeyDown(KEY_W)) camera.position = Vector3Add(camera.position, Vector3Scale(forward, CAMERA_SPEED * GetFrameTime()));
            if (IsKeyDown(KEY_S)) camera.position = Vector3Subtract(camera.position, Vector3Scale(forward, CAMERA_SPEED * GetFrameTime()));
            if (IsKeyDown(KEY_D)) camera.position = Vector3Add(camera.position, Vector3Scale(right, CAMERA_SPEED * GetFrameTime()));
            if (IsKeyDown(KEY_A)) camera.position = Vector3Subtract(camera.position, Vector3Scale(right, CAMERA_SPEED * GetFrameTime()));

            // Keep the camera looking at target (optional: move target together for free-fly)
            camera.target = Vector3Add(camera.position, forward);

            // --- Zoom with mouse wheel ---
            float wheel = GetMouseWheelMove();
            if (wheel != 0.0f) {
                camera.position = Vector3Add(camera.position, Vector3Scale(forward, wheel * CAMERA_ZOOM_SPEED));
                camera.target = Vector3Add(camera.target, Vector3Scale(forward, wheel * CAMERA_ZOOM_SPEED));
            }

            // Draw
            //----------------------------------------------------------------------------------
            BeginDrawing();
                ClearBackground(GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));

                BeginMode3D(camera);
                    // graph->draw();
                    // DrawModel(debugModel,position, 1.0f, WHITE);

                    for (auto& [name, model] : models) {
                        // auto* node = graph.find(name);
                        // if (node){
                        //     model.transform = node->transform.global;
                        // }

                        DrawModel(model.model, position, 1.0f, WHITE);
                    }

                    // DrawGrid(10, 1.0);
                EndMode3D();

                if (GuiButton((Rectangle){ 24, 24, 120, 30 }, "#191#Show Message")) showMessageBox = true;

                if (showMessageBox)
                {
                    int result = GuiMessageBox((Rectangle){ 85, 70, 250, 100 },
                        "#191#Message Box", "Hi! This is a message!", "Nice;Cool");

                    if (result >= 0) showMessageBox = false;
                }

            EndDrawing();
        }

        CloseWindow();

        // graph->deinit();
        if (closed) {return;}
        for (const auto& [name, model] : models) {
            UnloadModel(model.model);
        }
        closed = true;

        return;

    }

    void update() {
        std::lock_guard<std::mutex> lock(mutex);
        // std::cout << "updating " << std::this_thread::get_id() << std::endl;
        if (dirtyScene) {
            for (const auto& modelMsg : sceneMsg->models()){
                consumeModelMsg(modelMsg);
            }
            dirtyScene = false;
            // graph.updateGlobal();
            // std::cout << "-----" << std::endl;
            // graph.dump();
            // std::cout << "-----" << std::endl;
        }

        if (dirtyPose){
            
            for (const auto& pose : poseMsg->poses()){
                auto node = models.find(pose.name());
                if (node == models.end()){continue;}
                
                // Matrix transform;
                consumePose(node->second, pose.position(), pose.orientation());
            }
            dirtyPose = false;

        }

    }

    void consumeModelMsg(const vrsim::msgs::ModelMsg& msg) {
        
        if (!msg.is_collision() && models.find(msg.name()) == models.end()){// && models.find(msg.name()) == models.end()){
            if (msg.has_box()) {
                consumeBox(msg);
            }
            else if (msg.has_cylinder()) {
                consumeCylinder(msg);   
            }
            else if (msg.has_capsule()) {
                std::cout << "Capsule not implemented" << std::endl;
            }
            else if (msg.has_sphere()) {
                consumeSphere(msg);
            }
            else if (msg.has_plane()) {
                consumePlane(msg);
            }
            else if (msg.has_mesh()) {
                consumeMesh(msg);
                // std::cout << "Mesh not implemented" << std::endl;
            }
            else if (msg.has_elipsoid()) {
                std::cout << "Elipsoid not implemented" << std::endl;
            }
            else {
                consumeEmpty(msg);
            }
        }
        for (const auto& childModel : msg.models()){
            consumeModelMsg(childModel);
        }

    }

    void consumeEmpty(const vrsim::msgs::ModelMsg& msg){
    }

    void consumeBox(const vrsim::msgs::ModelMsg& msg) {


        models.emplace(msg.name(), Transform());

        float sx = msg.box().size().x();
        float sy = msg.box().size().y();
        float sz = msg.box().size().z(); 

        models[msg.name()].model = LoadModelFromMesh(GenMeshCube(sx,sy,sz));
        models[msg.name()].offset = MatrixIdentity();//(sx,sy,sz);

        consumePose(models[msg.name()],msg.position(),msg.orientation());
        consumeMaterial(models[msg.name()].model.materials[0],msg.material());
    }

    void consumeSphere(const vrsim::msgs::ModelMsg& msg) {


        models.emplace(msg.name(), Transform());

        float r = msg.sphere().radius();

        models[msg.name()].model = LoadModelFromMesh(GenMeshSphere(r,10,10));
        models[msg.name()].offset = MatrixIdentity();

        consumePose(models[msg.name()],msg.position(),msg.orientation());
        consumeMaterial(models[msg.name()].model.materials[0],msg.material());
    }

    void consumeCylinder(const vrsim::msgs::ModelMsg& msg) {


        models.emplace(msg.name(), Transform());

        float r = msg.cylinder().radius();
        float l = msg.cylinder().length();

        models[msg.name()].model = LoadModelFromMesh(GenMeshCylinder(r,l,10));
        models[msg.name()].offset = MatrixRotateX(DEG2RAD * 90.0f);

        consumePose(models[msg.name()],msg.position(),msg.orientation());
        consumeMaterial(models[msg.name()].model.materials[0],msg.material());
    }

    void consumePlane(const vrsim::msgs::ModelMsg& msg) {

        models.emplace(msg.name(), Transform());

        float sx = msg.plane().size().x();
        float sy = msg.plane().size().y();

        models[msg.name()].model = LoadModelFromMesh(GenMeshPlane(sx,sy,10,10));
        models[msg.name()].offset = MatrixRotateX(DEG2RAD * 90.0f);

        consumePose(models[msg.name()],msg.position(),msg.orientation());
        consumeMaterial(models[msg.name()].model.materials[0],msg.material());
    }

    void consumeMesh(const vrsim::msgs::ModelMsg& msg) {
        
        std::string filename = msg.mesh().filename(); 
        // std::cout << "Mesh " << filename << std::endl;
        
        fs::path root = "./models";

        fs::path path = "";
        bool found = false;
        for (auto& entry : fs::recursive_directory_iterator(root)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().filename() == filename) {
                path = fs::absolute(entry.path());
                found = true;
                break;
            }
        }

        if (!found){
            std::cout << "Mesh [" << filename << "] not found" << std::endl;
            return;
        }

        // small hot fix to load the texture manualy
        
        // else {
            //     std::cout << "Path " << path << std::endl;
            // }
            
        models.emplace(msg.name(), Transform());
        models[msg.name()].model = LoadModel(path.c_str());
        models[msg.name()].offset = MatrixIdentity();
        
        consumePose(models[msg.name()],msg.position(),msg.orientation());
        std::cout << "Extension: " << path.extension() << std::endl;
        if (path.extension() == ".obj"){
            std::cout << path.parent_path() << std::endl;

            fs::path pngPath;
            int pngCount = 0;

            for (auto& entry : fs::directory_iterator(path.parent_path())) {
                if (!entry.is_regular_file()) continue;
                if (entry.path().extension() == ".png") {
                    pngPath = entry.path();
                    pngCount++;
                    if (pngCount > 1) break; // more than one PNG, abort
                }
            }
            
            if (pngCount == 1) {
                pngPath = fs::absolute(pngPath);
                std::cout << "Diffuse path: " << pngPath << std::endl;
                Texture2D texture = LoadTexture(pngPath.c_str()); // Load model texture
                models[msg.name()].model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;   
            } else {
                Image checked = GenImageColor(1, 1,GRAY);
                Texture2D texture = LoadTextureFromImage(checked);
                UnloadImage(checked);
                models[msg.name()].model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;   
            }

        }
        else {

        }
        // consumeMaterial(models[msg.name()].model.materials[0],msg.material());


    }


    void consumePose(Matrix& transform, float x, float y, float z, float qx, float qy, float qz, float qw){
        Matrix translation = MatrixTranslate(x, y, z);
        Matrix rotation = QuaternionToMatrix({qx,qy,qz,qw});
        
        transform = MatrixMultiply(rotation, translation);
    }

    void consumePose(Matrix& transform, const vrsim::msgs::vector3& position, const vrsim::msgs::quaternion& orientation){
        Matrix translation = MatrixTranslate(position.x(), position.y(), position.z());
        Matrix rotation = QuaternionToMatrix({orientation.x(), orientation.y(), orientation.z(), orientation.w()});
        transform = MatrixMultiply(rotation, translation);        
        // transform =  MatrixMultiply(
        //     MatrixRotateX(DEG2RAD * -90.0f),
        //     MatrixMultiply(rotation, translation)
        // );
    }

    void consumePose(Transform& transform, const vrsim::msgs::vector3& position, const vrsim::msgs::quaternion& orientation){
        Matrix translation = MatrixTranslate(position.x(), position.y(), position.z());
        Matrix rotation = QuaternionToMatrix({orientation.x(), orientation.y(), orientation.z(), orientation.w()});
        transform.model.transform = MatrixMultiply(
            transform.offset,
            MatrixMultiply(rotation, translation)
        );        
        // transform =  MatrixMultiply(
        //     MatrixRotateX(DEG2RAD * -90.0f),
        //     MatrixMultiply(rotation, translation)
        // );
    }

    void consumeMaterial(Material& material, const vrsim::msgs::MaterialMsg& msg) {
        // Image checked = GenImageChecked(2, 2, 1, 1, RED, GREEN);
        // Texture2D texture = LoadTextureFromImage(checked);
        // UnloadImage(checked);
        Color diffuse = {
            static_cast<unsigned char>(msg.diffuse().r()*255),
            static_cast<unsigned char>(msg.diffuse().g()*255),
            static_cast<unsigned char>(msg.diffuse().b()*255),
            static_cast<unsigned char>(msg.diffuse().a()*255)
        };
        material.maps[MATERIAL_MAP_DIFFUSE].color = diffuse;
    }

    // Endpoint [PoseArray/Get]
    void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg) {
        std::lock_guard<std::mutex> lock(mutex);
        poseMsg = msg;
        dirtyPose = true;
    };

    void receive_Scene_Get(UserConfigPtr user, std::shared_ptr<Scene> msg) override {        
        std::lock_guard<std::mutex> lock(mutex);
        sceneMsg = msg;
        dirtyScene = true;
    }

};
}