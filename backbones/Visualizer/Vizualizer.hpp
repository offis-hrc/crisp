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

    std::unique_ptr<SceneGraph> graph;

    // =====================
    //  Managment Functions
    // =====================

    std::atomic_bool running;
    std::thread renderThread;
    void raylibWorker() {

        InitWindow(400, 200, "raygui - controls test suite");
        SetTargetFPS(60);

        bool showMessageBox = false;

        while (!WindowShouldClose() && running)
        {
            // Draw
            //----------------------------------------------------------------------------------
            BeginDrawing();
                ClearBackground(GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));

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
        return;

    }
    // void raylibWorker() {

        
    //     int screenWidth = 800;
    //     int screenHeight = 600;
    //     const char* windowTitle = "Crisp- Visualizer";
    //     SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    //     InitWindow(screenWidth, screenHeight, windowTitle);
    //     SetTargetFPS(60);

    //     // Orbit camera parameters
    //     float distance = 10.0f;
    //     float azimuth = 0.0f;
    //     float elevation = 20.0f * DEG2RAD;

    //     Vector3 target = { 0.0f, 0.0f, 0.0f };

    //     while (!WindowShouldClose() && running) {
    //         // Mouse input for orbit
    //         if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
    //             Vector2 delta = GetMouseDelta();
    //             azimuth -= delta.x * 0.01f;
    //             elevation += delta.y * 0.01f;

    //             const float minElev = -85 * DEG2RAD;
    //             const float maxElev = 85 * DEG2RAD;
    //             if (elevation < minElev) elevation = minElev;
    //             if (elevation > maxElev) elevation = maxElev;
    //         }

    //         // Scroll to zoom
    //         distance -= GetMouseWheelMove();
    //         if (distance < 2.0f) distance = 2.0f;
    //         if (distance > 50.0f) distance = 50.0f;

    //         if (IsKeyDown(KEY_W)) target.z = target.z - 0.1;
    //         if (IsKeyDown(KEY_S)) target.z = target.z + 0.1;
    //         if (IsKeyDown(KEY_A)) target.x = target.x - 0.1;
    //         if (IsKeyDown(KEY_D)) target.x = target.x + 0.1;
    //         if (IsKeyDown(KEY_Q)) target.y = target.y + 0.1;
    //         if (IsKeyDown(KEY_E)) target.y = target.y - 0.1;

    //         // Spherical to Cartesian
    //         Vector3 cameraPos = {
    //             target.x + distance * cosf(elevation) * sinf(azimuth),
    //             target.y + distance * sinf(elevation),
    //             target.z + distance * cosf(elevation) * cosf(azimuth)
    //         };


    //         Camera3D camera = { 0 };
    //         camera.position = cameraPos;
    //         camera.target = target;
    //         camera.up = { 0.0f, 1.0f, 0.0f };
    //         camera.fovy = 45.0f;
    //         camera.projection = CAMERA_PERSPECTIVE;

    //         graph->update();

    //         BeginDrawing();
    //         ClearBackground(RAYWHITE);

    //         BeginMode3D(camera);

    //         // Grid and Cube
    //         DrawGrid(20, 1.0f);
    //         // DrawCube({0.0,0.0,0.0}, 2.0f, 2.0f, 2.0f, BLUE);
    //         // DrawCubeWires({0.0,0.0,0.0}, 2.0f, 2.0f, 2.0f, DARKBLUE);

    //         EndMode3D();

    //         // DrawText("Left Drag: Orbit | Scroll: Zoom", 10, 10, 20, GRAY);

    //         graph->draw();

    //         EndDrawing();
    //     }

    //     if (IsWindowReady()) {
    //         CloseWindow();
    //     }
    // }

    // void stopRaylib


    void onPose(const std::string& endpoint, std::shared_ptr<Pose> msg) {
        // Log::info("Pose Msg");
    };

    // Endpoint [PoseArray/Set]
    void onPoseArray(const std::string& endpoint, std::shared_ptr<PoseArray> msg) {
        // Log::info("Pose Array Msg");
    };

    void onSceneGet(const std::string& endpoint, std::shared_ptr<Scene> msg) {        
        // Log::info(msg->DebugString());
        graph->updateScene(msg);
    }

    void onSceneChange(const std::string& endpoint, std::shared_ptr<Request> msg) { 
   
    };


    // void userEnterVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
    //     std::cout << "User entered " << std::endl;
    // }

    // void userExitVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override { 
    //     std::cout << "User exited " << std::endl;
    // }




};
}