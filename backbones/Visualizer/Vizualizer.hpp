#pragma once

// #include "raygui.h"

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"

#include <map>
#include <atomic>
#include <thread>

#include "Crisp/Backbone/Backbone.hpp"
#include "Crisp/Common/Logging.hpp"

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Collision.pb.h"
#include "Time.pb.h"

#include "SceneGraph.hpp"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#define CAMERA_MOUSE_MOVE_SENSITIVITY 0.005f
#include "rcamera.h"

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

    void initilize() override {
        // graph = std::make_unique<SceneGraph>();
    }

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

    // std::unique_ptr<SceneGraph> graph;

    struct Transform {
        Matrix local;   // local transform relative to parent
        Matrix global;  // cached global transform
    };

    struct TransformGraph {
        struct Node {
            std::string name;
            Transform transform;
            Node* parent = nullptr;
            std::vector<Node*> children;
        };

        Node* root;
        std::map<std::string, Node> nodes;

        Node* createNode(const std::string& name, const Matrix& local, Node* parent = nullptr) {
            Node node;
            node.name = name;
            node.transform.local = local;
            node.transform.global = MatrixIdentity();
            node.parent = parent;

            auto [it, ok] = nodes.emplace(name, std::move(node));
            Node* nodePtr = &it->second;

            if (parent) {
                parent->children.push_back(nodePtr);
            } else if (!root) {
                root = nodePtr;
            }

            updateGlobal(nodePtr); // initialize global transform
            return nodePtr;
        }

        Node* find(const std::string& name) {
            auto it = nodes.find(name);
            if (it != nodes.end()) return &it->second;
            return nullptr;
        }

        bool has(const std::string& name){
            auto it = nodes.find(name);
            return it != nodes.end();
        }

        void updateGlobal(Node* node) {
            if (node->parent) {
                node->transform.global = MatrixMultiply(
                    node->transform.local,
                    node->parent->transform.global
                );
            } else {
                node->transform.global = node->transform.local;
            }
            for (Node* child : node->children) {
                updateGlobal(child);
            }
        }

        void setGlobal(Node* node, const Matrix& newGlobal) {
            if (node->parent) {
                // local = global * inverse(parentGlobal)
                Matrix invParent = MatrixInvert(node->parent->transform.global);
                node->transform.local = MatrixMultiply(newGlobal, invParent);
            } else {
                node->transform.local = newGlobal;
            }
            updateGlobal(node);
        }
    };

    TransformGraph graph;

    bool closed = false;
    std::unordered_map<std::string,Model> models;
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
        Camera camera = { { 5.0f, 5.0f, 5.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, 45.0f, 0 };
        // Model drawing position
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        InitWindow(400, 200, "raygui - controls test suite");
        
        SetTargetFPS(60);

        // Model debugModel = LoadModelFromMesh(GenMeshCube(2.0f, 1.0f, 2.0f));

        // Image checked = GenImageChecked(2, 2, 1, 1, RED, GREEN);
        // Texture2D texture = LoadTextureFromImage(checked);
        // UnloadImage(checked);
        // debugModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;

        bool showMessageBox = false;

        while (!WindowShouldClose() && running)
        {

            // update graph
            // graph->update();
            this->update();
            
            // Update Camera
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                Vector2 mousePositionDelta = GetMouseDelta();
                CameraYaw(&camera, -mousePositionDelta.x*CAMERA_MOUSE_MOVE_SENSITIVITY, true);
                CameraPitch(&camera, -mousePositionDelta.y*CAMERA_MOUSE_MOVE_SENSITIVITY, true, true, false);
            }
            // UpdateCamera(&camera, CAMERA_ORBITAL);

            // Draw
            //----------------------------------------------------------------------------------
            BeginDrawing();
                ClearBackground(GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));

                BeginMode3D(camera);
                    // graph->draw();
                    // DrawModel(debugModel,position, 1.0f, WHITE);

                    for (auto& [name, model] : models) {
                        auto* node = graph.find(name);
                        if (node){
                            model.transform = node->transform.global;
                        }
                        
                        

                        DrawModel(model, position, 1.0f, WHITE);
                    }

                    DrawGrid(10, 1.0);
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
            UnloadModel(model);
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
        }

        if (dirtyPose){
            
            for (const auto& pose : poseMsg->poses()){
                auto* node = graph.find(pose.name());
                if (!node){continue;}
                
                Matrix transform;
                consumePose(transform, pose.position(), pose.orientation());
                graph.setGlobal(node,transform);

            }
            dirtyPose = false;

        }

    }

    void consumeModelMsg(const vrsim::msgs::ModelMsg& msg) {
        
        if (!msg.is_collision() && !graph.has(msg.name())){// && models.find(msg.name()) == models.end()){
            if (msg.has_box()) {
                consumeBox(msg);
            }
            else if (msg.has_cylinder()) {
                
            }
            else if (msg.has_capsule()) {
                
            }
            else if (msg.has_sphere()) {
                
            }
            else if (msg.has_plane()) {
                
            }
            else if (msg.has_mesh()) {
                
            }
            else if (msg.has_elipsoid()) {
                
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
        std::cout << "Doing empty " << msg.name() << std::endl;
        
        auto parts = splitName(msg.name());
        TransformGraph::Node* parent = nullptr;
        if (parts.size() > 1){
            parent = graph.find(parts[parts.size()-2]);
            if (!parent){
                std::cout << "Parent ["<<parts[parts.size()-2]<<"] of ["<<msg.name()<<"] not yet Got"<< std::endl;
                return;
            }
        }
        TransformGraph::Node* node = graph.createNode(msg.name(), MatrixIdentity(), parent);
        
        Matrix transform;
        consumePose(transform,msg.position(),msg.orientation());
        graph.setGlobal(node,transform);

    }

    void consumeBox(const vrsim::msgs::ModelMsg& msg) {
        std::cout << "Doing box " << msg.name() << std::endl;

        auto parts = splitName(msg.name());
        // for (auto& p : parts) {
        //     std::cout << "\t" << p << std::endl;
        // }
        TransformGraph::Node* parent = nullptr;
        if (parts.size() > 1){
            parent = graph.find(parts[parts.size()-2]);
            if (!parent){
                std::cout << "Parent ["<<parts[parts.size()-2]<<"] of ["<<msg.name()<<"] not yet Got"<< std::endl;
                return;
            }
        }

        TransformGraph::Node* node = graph.createNode(msg.name(), MatrixIdentity());

        models.emplace(msg.name(), Model());

        float sx = msg.box().size().x();
        float sy = msg.box().size().y();
        float sz = msg.box().size().z(); 


        models[msg.name()] = LoadModelFromMesh(GenMeshCube(sx,sy,sz));
        consumePose(models[msg.name()].transform,msg.position(),msg.orientation());

        consumeMaterial(models[msg.name()].materials[0],msg.material());
        // models[msg.name()].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;


        // consumeMaterial(model.materials[0], msg.material());

    }

    void consumePose(Matrix& transform, float x, float y, float z, float qx, float qy, float qz, float qw){
        Matrix translation = MatrixTranslate(x, y, z);
        Matrix rotation = QuaternionToMatrix({qx,qy,qz,qw});
        // Matrix rotation = MatrixMultiply(
        //     MatrixRotateX(DEG2RAD * -90.0f),
        //     QuaternionToMatrix({qx,qy,qz,qw})
        // );

        // Matrix correction = MatrixRotateX(DEG2RAD * -90.0f);

        transform = MatrixMultiply(
            MatrixRotateX(DEG2RAD * -90.0f), 
            MatrixMultiply(rotation, translation)
        );
    }

    void consumePose(Matrix& transform, const vrsim::msgs::vector3& position, const vrsim::msgs::quaternion& orientation){
        Matrix translation = MatrixTranslate(position.x(), position.y(), position.z());
        Matrix rotation = QuaternionToMatrix({orientation.x(), orientation.y(), orientation.z(), orientation.w()});
        transform = MatrixMultiply(
            MatrixMultiply(rotation, translation),
            MatrixRotateX(DEG2RAD * -90.0f)
        );
        // Matrix rotation = MatrixMultiply(
        //     MatrixRotateX(DEG2RAD * -90.0f),
        //     QuaternionToMatrix({orientation.x(), orientation.y(), orientation.z(), orientation.w()})
        // );
        
        // transform = MatrixMultiply(rotation, translation);
    }

    void consumeMaterial(Material& material, const vrsim::msgs::MaterialMsg& msg) {
        Image checked = GenImageChecked(2, 2, 1, 1, RED, GREEN);
        Texture2D texture = LoadTextureFromImage(checked);
        UnloadImage(checked);
        material.maps[MATERIAL_MAP_DIFFUSE].texture = texture;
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