#pragma once

#include <vector>
#include <memory>
#include <string>

#include <mujoco/mjmodel.h>



struct Node;
struct Geom;
struct LightNode;
struct ControllerInfo;
using NodePtr = std::shared_ptr<Node>;

enum GeomType {
    PLANE        = 0,        // plane
    SPHERE,                  // sphere
    CAPSULE,                 // capsule
    ELLIPSOID,               // ellipsoid
    CYLINDER,                // cylinder
    BOX,                     // box
    MESH,                    // mesh
    SDF,                     // sdf
};

struct ControllerInfo {
    int clientID;
    // NodePtr mocapBody = nullptr;
    NodePtr collisionBody = nullptr;

    NodePtr dummyGrabBody = nullptr;
    NodePtr grabRefBody = nullptr;
    // NodePtr poseBody = nullptr;

    bool right;

    int equalityID = 0;
};

struct Node {
    NodePtr parent = nullptr;
    std::vector<NodePtr> children;
    std::vector<NodePtr> siblings;
    std::string name;
    std::string full_name;
    bool root = false;
    int bodyid;
    mjtObj type;

    std::vector<Geom> geoms;
    std::vector<LightNode> lights;

    bool is_static = false;

    bool dirty = false;
    mjtNum pos[3] = {0.0,0.0,0.0};
    mjtNum quat[4] = {1.0,0.0,0.0,0.0};
    // float pos[3];
    // float quat[3];

    bool mocapController = false;
    ControllerInfo controller;
};

struct Geom {
    std::string name;
    std::string full_name;
    int bodyid;
    int geomid;
    GeomType type;
    float size[3];

    bool double_geom = false;
    int double_id;

    bool isVisualOnly = false;
    bool isCollisionOnly = false;

    bool dirty = false;
    mjtNum pos[3] = {0.0,0.0,0.0};
    mjtNum quat[4] = {1.0,0.0,0.0,0.0};

    // not all are neccesary maybe custom structs for each type
    bool has_rgba = false;
    float rgba[4];

    bool has_material = false;
    int matid = -1;
    // std::string material;
    
    std::string mesh;
};

struct Contact {
    
    // Message Fields
    int id1 = -1;
    int id2 = -1;

    Geom* geom1;
    Geom* geom2;

    mjtNum depth = 0;
    mjtNum contactPos[3] = {0.0,0.0,0.0};

    // keeping Track of alive collision
    bool dirty = true;

    int occurences = 0;

    bool operator==(const Contact& other){
        return id1 == other.id1 && id2 == other.id2;
    }

};

struct LightNode {
    std::string name;
    std::string full_name;
    int bodyid;
    int lightid;

    bool directional;

    mjtNum pos[3] = {0.0,0.0,0.0};
    mjtNum dir[3] = {0.0,0.0,0.0};

    float ambient[3];
    float diffuse[3];
    float specular[3];
};