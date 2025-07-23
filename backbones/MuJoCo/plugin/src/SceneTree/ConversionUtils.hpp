#pragma once

#include "Node.hpp"

#include "Scene.pb.h"
#include "Model.pb.h"
#include "Pose.pb.h"

#include <cmath> // For sqrt

using namespace vrsim::msgs;

ModelMsg body2model(NodePtr node);
ModelMsg geom2model(const Geom &geom, bool setCollision = false);
void node2pose(Pose* msg, NodePtr node);
void geom2pose(Pose* msg, const Geom &geom);
void geom2pose2(Pose* msg, Geom* geom);


// void v_global2parent(float res[3],float pos[3], float parent[3]);
// void q_global2parent(float res[4],float pos[4], float parent[4]);

inline void node2pose(Pose* msg, NodePtr node){

    msg->set_name(node->full_name);
    msg->mutable_position()->set_x(node->pos[0]);
    msg->mutable_position()->set_y(node->pos[1]);
    msg->mutable_position()->set_z(node->pos[2]);
    msg->mutable_orientation()->set_x(node->quat[1]);
    msg->mutable_orientation()->set_y(node->quat[2]);
    msg->mutable_orientation()->set_z(node->quat[3]);
    msg->mutable_orientation()->set_w(node->quat[0]);
}

inline void geom2pose(Pose* msg, const Geom &geom) {
    // std::cout << "------------" <<std::endl;
    // std::cout << "0.1-";
    
    // std::cout << "ID: "<< geom.geomid << " - "<< geom.name.size() << " - "<< geom.full_name.size() << std::endl;


    msg->set_name(geom.full_name);
    // std::cout << "1.1-";
    msg->mutable_position()->set_x(geom.pos[0]);
    msg->mutable_position()->set_y(geom.pos[1]);
    msg->mutable_position()->set_z(geom.pos[2]);
    msg->mutable_orientation()->set_x(geom.quat[1]);
    msg->mutable_orientation()->set_y(geom.quat[2]);
    msg->mutable_orientation()->set_z(geom.quat[3]);
    msg->mutable_orientation()->set_w(geom.quat[0]);
}

inline void geom2pose2(Pose* msg, Geom* geom) {
    // std::cout << "------------" <<std::endl;
    // std::cout << "0.1-";
    
    // std::cout << "ID: "<< geom->geomid << " - "<< geom->name.size() << " - "<< geom->full_name.size() << std::endl;
    msg->set_name(geom->full_name);
    // std::cout << "0.1-";
    msg->mutable_position()->set_x(geom->pos[0]);
    msg->mutable_position()->set_y(geom->pos[1]);
    msg->mutable_position()->set_z(geom->pos[2]);
    // std::cout << "0.2-"; 
    msg->mutable_orientation()->set_x(geom->quat[1]);
    msg->mutable_orientation()->set_y(geom->quat[2]);
    msg->mutable_orientation()->set_z(geom->quat[3]);
    msg->mutable_orientation()->set_w(geom->quat[0]);
    // std::cout << "0.3" << std::endl;
}

inline ModelMsg body2model(NodePtr node){
    ModelMsg model;
    // std::cout << "["<<node->bodyid<<"]"<<"full name: " << node->full_name << std::endl;;
    model.set_name(node->full_name);
    
    model.set_is_static(node->is_static);

    // TODO get position and orientation
    model.mutable_position()->set_x(node->pos[0]);
    model.mutable_position()->set_y(node->pos[1]);
    model.mutable_position()->set_z(node->pos[2]);
    model.mutable_orientation()->set_x(node->quat[1]);
    model.mutable_orientation()->set_y(node->quat[2]);
    model.mutable_orientation()->set_z(node->quat[3]);
    model.mutable_orientation()->set_w(node->quat[0]);

    for (auto geom : node->geoms){
        // We dont need a collision shape, when the root model is static
        if (geom.isVisualOnly){
            model.add_models()->CopyFrom(geom2model(geom, false));
        }
        else if (geom.isCollisionOnly){
            if (node->is_static) {continue;}
            // std::cout << "Collision model and " << node->is_static << std::endl;
            ModelMsg _geom = geom2model(geom, true);
            if (_geom.empty()) {continue;}
            model.add_models()->CopyFrom(_geom);
        }

        // Should not happen anymore
        else {
            std::cerr << "[ConversionUtils.hpp 62] Should be unreachable code" << std::endl;
            model.add_models()->CopyFrom(geom2model(geom, false));
            ModelMsg _geom = geom2model(geom, true);
            if (_geom.empty()) {continue;}
            model.add_models()->CopyFrom(_geom);
        }
    }

    for (auto child : node->children){
        model.add_models()->CopyFrom(body2model(child));
    }

    return model;
}

inline ModelMsg geom2model(const Geom &geom, bool setCollision){

    ModelMsg model;
    model.set_name(geom.full_name);

    if (setCollision) {
        model.set_is_collision(true);
    }

    model.mutable_position()->set_x(geom.pos[0]);
    model.mutable_position()->set_y(geom.pos[1]);
    model.mutable_position()->set_z(geom.pos[2]);
    model.mutable_orientation()->set_x(geom.quat[1]);
    model.mutable_orientation()->set_y(geom.quat[2]);
    model.mutable_orientation()->set_z(geom.quat[3]);
    model.mutable_orientation()->set_w(geom.quat[0]);

    // has no scale modifier

    // collision and visual models are the same, so maybe make two of each ?
    // FIXME maybe there is a different way, look at sdf to xml converter

    // Material is treated as only diffuse for now
    if (geom.has_rgba || geom.has_material) {
        model.mutable_material()->mutable_diffuse()->set_r(geom.rgba[0]);
        model.mutable_material()->mutable_diffuse()->set_g(geom.rgba[1]);
        model.mutable_material()->mutable_diffuse()->set_b(geom.rgba[2]);
        model.mutable_material()->mutable_diffuse()->set_a(geom.rgba[3]);
    }

    switch (geom.type)
    {
    case GeomType::PLANE: {
        model.mutable_plane()->mutable_normal()->set_x(0);
        model.mutable_plane()->mutable_normal()->set_y(0);
        model.mutable_plane()->mutable_normal()->set_z(1);

        float x = geom.size[0] * 2;
        float y = geom.size[1] * 2;
        if (geom.size[0] == 0 || geom.size[0] == 0){
            x = 10000;
            y = 10000;
        }
        model.mutable_plane()->mutable_size()->set_x(x);
        model.mutable_plane()->mutable_size()->set_y(y);
        break;
    }
    case GeomType::SPHERE:{
        model.mutable_sphere()->set_radius(geom.size[0]);
        break;
    }
    // TODO
    case GeomType::CAPSULE:
        model.mutable_capsule()->set_radius(geom.size[0]);
        model.mutable_capsule()->set_length(geom.size[1]*2);
        break;
    // TODO
    case GeomType::ELLIPSOID:
        break;
    
    case GeomType::CYLINDER:
        model.mutable_cylinder()->set_radius(geom.size[0]);
        model.mutable_cylinder()->set_length(geom.size[1]*2);
        break;
    case GeomType::BOX:
        model.mutable_box()->mutable_size()->set_x(geom.size[0]);
        model.mutable_box()->mutable_size()->set_y(geom.size[1]);
        model.mutable_box()->mutable_size()->set_z(geom.size[2]);
        break;
    case GeomType::MESH:
        model.mutable_mesh()->set_filename(geom.mesh);
        break;
    case GeomType::SDF:
        if (setCollision){
            model.set_empty(true);
        }
        model.mutable_mesh()->set_filename(geom.mesh);
        break;
    default:
        break;
    }

    return model;
}

// inline vrsim::msgs::Light light2light(const LightNode &light){
//     vrsim::msgs::Light msg;

//     msg.set_name(light.full_name);

//     msg.mutable_position()->set_x(geom.pos[0]);
//     msg.mutable_position()->set_y(geom.pos[1]);
//     msg.mutable_position()->set_z(geom.pos[2]);
//     msg.mutable_direction()->set_x(geom.dir[0]);
//     msg.mutable_direction()->set_y(geom.dir[1]);
//     msg.mutable_direction()->set_z(geom.dir[2]);

//     if (light.directional){
//         msg.set_type(Light::LightType::DIRECTIONAL);
//     }
//     else {
//         msg.set_type(Light::LightType::SPOT);
//     }

//     msg.mutable_diffuse()->set_r(light.diffuse[0]);
//     msg.mutable_diffuse()->set_g(light.diffuse[1]);
//     msg.mutable_diffuse()->set_b(light.diffuse[2]);
//     msg.mutable_diffuse()->set_a(1);

//     msg.mutable_specular()->set_r(geom.specular[0]);
//     msg.mutable_specular()->set_g(geom.specular[1]);
//     msg.mutable_specular()->set_b(geom.specular[2]);
//     msg.mutable_specular()->set_a(1);

//     return msg;

// }

inline void conv_2vec3(float vec[3], vector3 msg){
    vec[0] = msg.x();vec[1] = msg.y();vec[2] = msg.z();
}

inline void conv_2quat(float vec[4], quaternion msg){
    vec[0] = msg.w();vec[1] = msg.x();vec[2] = msg.y();vec[3] = msg.z();
}

inline void conv_2vec3(mjtNum vec[3], vector3 msg){
    vec[0] = msg.x();vec[1] = msg.y();vec[2] = msg.z();
}

inline void conv_2quat(mjtNum vec[4], quaternion msg){
    vec[0] = msg.w();vec[1] = msg.x();vec[2] = msg.y();vec[3] = msg.z();
}

inline void conv_2msg(float vec[3], vector3 *msg){
    msg->set_x(vec[0]);msg->set_y(vec[1]);msg->set_z(vec[2]);
}

inline void conv_2msg(float vec[4], quaternion *msg){
    msg->set_w(vec[0]);msg->set_x(vec[1]);msg->set_y(vec[2]);msg->set_z(vec[3]);
}

inline void conv_2msg(mjtNum vec[3], vector3 *msg){
    msg->set_x(vec[0]);msg->set_y(vec[1]);msg->set_z(vec[2]);
}

inline void conv_2msg(mjtNum vec[4], quaternion *msg){
    msg->set_w(vec[0]);msg->set_x(vec[1]);msg->set_y(vec[2]);msg->set_z(vec[3]);
}

inline bool comp(const mjtNum *vec1, const mjtNum *vec2, int n,  float thresh = 0.00001) {
    for (int i = 0; i < n; i++){
        if (std::abs(static_cast<float>(vec1[i] - vec2[i])) > thresh) {return false;}
    }
    return true;
}