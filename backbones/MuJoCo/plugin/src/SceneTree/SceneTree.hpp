#pragma once

// ===========================================
//      The Scene Tree
// ===========================================
// The scene tree is responsible for keeping track of the present
// models geometry and pose. It is takes care of sending the Scene Message
// every N seconds and when noticing a change in an objects Pose, it creates
// a PoseArray message
// Endpoints serviced:
// - Scene/Get
// - PoseArray/Get
// Endpoints receiving
// - Pose/Set
// - PoseArray/Set
// - (internal) Factory/Create
// - (internal) Factory/Destroy

#include <mujoco/mjdata.h>
#include <mujoco/mjmodel.h>
#include <mujoco/mjplugin.h>
#include <mujoco/mjtnum.h>
#include <mujoco/mjvisualize.h>
#include <mujoco/mujoco.h>

#include <vector>
#include <map>
#include <memory>
#include <algorithm>
#include <iterator>
#include <chrono>
#include <iostream>
#include <sstream>
#include <optional>
		
#include "../Socket/Socket.hpp"

#include "ConversionUtils.hpp"
#include "Node.hpp"

#include "../Interactables/Controller.hpp"

#include "HandState.pb.h"

class SceneTree {
public:
    SceneTree(const mjModel* m, mjData* d, std::shared_ptr<websockets::Websocket> socket) : m(m), d(d), socket(socket){
        this->createTree();
        this->update();
        this->socket->endpointEvents["Hand/Set"].connect<&SceneTree::onHandMsg>(this);
        this->socket->endpointEvents["Skeleton/Set"].connect<&SceneTree::onSkeletonMsg>(this);

    }

    int counter = 0;
    bool get_once = true;

    // Geometry is Fixed for a mjModel only when it is recompiled, does it
    // get changed, so this only needs to be done once
    void update(){
        
        auto now = std::chrono::high_resolution_clock::now();
        auto t = std::chrono::duration_cast<std::chrono::microseconds>(now - lastSendFullPose);
        // every 0.5 seconds send all poses regardless of if they have changed.
        // Prevents discrepancies between MuJoCo and VR
        
        bool full = false;
        if (t >= periodFullPose){
            lastSendFullPose = now;
            full = true;
        }

        updatePoses(true);
        for (auto c : controller){
            // std::cout << "C update" << std::endl;
            c->update();

        }

        // if (counter >= 80 && get_once){
        //     get_once = false;
        //     std::cout << "-------------------" << std::endl;

        //     std::string s = this->sceneMsg().DebugString();
        //     std::cout << s << std::endl; 

        //     for (auto child : find(0)->children){
        //         for (auto geom : child->geoms) {
        //             if (geom.type == GeomType::MESH){
        //                 std::cout << geom.name << ":" << std::endl;

        //                 int mesh_id = m->geom_dataid[geom.geomid];
        //                 int m3 = mesh_id * 3;
        //                 int m4 = mesh_id * 4;
        //                 std::cout << "\t" << m->mesh_pos[m3] << "|" << m->mesh_pos[m3+1]<< "|" << m->mesh_pos[m3+2] <<std::endl;
        //                 std::cout << "\t" << m->mesh_pos[m4+1] << "|" << m->mesh_pos[m4+2]<< "|" << m->mesh_pos[m4+3] << "|" << m->mesh_pos[(geom.geomid*4)+0] <<std::endl;
        //             }
        //         }
        //         for (auto child2 : child->children){
        //             for (auto geom : child2->geoms) {
        //                 if (geom.type == GeomType::MESH){
        //                     std::cout << geom.name << ":" << std::endl;

        //                     int mesh_id = m->geom_dataid[geom.geomid];
        //                     int m3 = mesh_id * 3;
        //                     int m4 = mesh_id * 4;
        //                     mjtNum q[4];
        //                     mju_copy4(q,m->mesh_quat + mesh_id * 4);
        //                     mju_normalize4(q);
        //                     std::cout << "\t" << m->mesh_pos[m3] << "|" << m->mesh_pos[m3+1]<< "|" << m->mesh_pos[m3+2] <<std::endl;
        //                     std::cout << "\t" << m->mesh_pos[m4+1] << "|" << m->mesh_pos[m4+2]<< "|" << m->mesh_pos[m4+3] << "|" << m->mesh_pos[(geom.geomid*4)+0] <<std::endl;
        //                     std::cout << "\t" << q[1] << "|" << q[2]<< "|" << q[3] << "|" << q[0] <<std::endl;
        //                 }
        //             }
        //         }
        //     }

        // }
        // else {
        //     counter++;
        // }

    }

    void createTree() {
        std::vector<isControllerInfo> controllerInfos;
        for (int bodyid=0; bodyid < m->nbody; ++bodyid){
            
            NodePtr ptr = find(bodyid);
            if (!ptr) {
                ptr = add(bodyid, mjOBJ_BODY);
            }

            isControllerInfo info = Controller::isController(ptr->name);
            if (info.isController){
                ptr->mocapController = true;
                info.controllerNode = ptr;
                controllerInfos.push_back(info);
                // std::cout << "Found controller " << ptr->name << std::endl;
            }
            const int geomnum = m->body_geomnum[bodyid]; 
            if (geomnum >= 1) {
                const int startaddr = m->body_geomadr[bodyid];
                for (int geomid = startaddr; geomid < startaddr+geomnum; ++geomid){
                    this->handleGeom(geomid);
                }
            }
            // std::cout << "Body: " << ptr->full_name << std::endl;
        }
        // struct Light {
        //     std::string name;
        //     std::string full_name;
        //     int bodyid;
        //     int lightid;

        //     mjtNum pos[3] = {0.0,0.0,0.0};
        //     mjtNum dir[3] = {0.0,0.0,0.0};

        //     float ambient[3];
        //     float diffuse[3];
        //     float specular[3];
        // };
        // for (int lightid=0; lightid < m->nlight; ++lightid){
        //     int bodyid = m->light_bodyid[lightid];
        //     NodePtr node = find(bodyid);
        //     if (!node){continue;}

        //     LightNode light;

        //     std::string name = node->name + "_light_" + std::to_string(node->lights.size());
        //     light.name = name;
        //     light.full_name = node->name + "::" + name;
        //     light.bodyid = bodyid;
        //     light.lightid = lightid;
        //     light.directional = m->light_directional[lightid];

        //     mju_copy3(light.pos,(light_pos0 + lightid * 3));
        //     mju_copy3(light.dir,(light_dir0 + lightid * 3));
        //     std::copy(
        //         (light_ambient + lightid * 3),
        //         (light_ambient + lightid * 3+2),
        //         light.ambient
        //     );
        //     std::copy(
        //         (light_diffuse + lightid * 3),
        //         (light_diffuse + lightid * 3+2),
        //         light.diffuse
        //     );
        //     std::copy(
        //         (light_specular + lightid * 3),
        //         (light_specular + lightid * 3+2),
        //         light.specular
        //     );

        //     node->lights.push_back(light);

        // }

        for (auto ptr : find(0)->children){
            ptr->is_static = checkStatic(ptr);
            // propagate the static flag up the body chain
            recursiveSetStatic(ptr,ptr->is_static);
        }


        for (auto info : controllerInfos){
            NodePtr root = info.controllerNode;
            NodePtr collision = find(info.secondaryBody);
            if (!collision) {std::cerr << "No collision model ["<<info.secondaryBody<<"] for " << root->name << " controller" << std::endl; continue;}

            std::string side = (info.right) ? "right" : "left";


            NodePtr dummy = find("vrsim_"+std::to_string(info.clientid)+"_dummygrab_" + side);
            NodePtr grab = find("vrsim_"+std::to_string(info.clientid)+"_grabpoint_" + side);
            // NodePtr ref = find("vrsim_position_reference_" + side + "_" + std::to_string(info.clientid));


            if(!dummy || !grab) {std::cerr << "No dummy or grab bodies for " << root->name << " controller" << std::endl; continue;}


            std::string equality_name = "vrsim_"+std::to_string(info.clientid)+"_grab_" + side;
            int eqID = -1;
            for (int id = 0;id< m->neq;id++){
                const char* c = mj_id2name(m, mjOBJ_EQUALITY, id);
                if (c == NULL) {
                    continue;
                }
                std::string c_eq = std::string(c);
                if (c_eq == equality_name){
                    eqID = id;
                    break;
                }
            }
            
            // if(eqID < 0) {std::cerr << "No grab Equality constraint for " << root->name << " controller" << std::endl; continue;}

            root->controller.clientID = info.clientid;
            root->controller.collisionBody = collision;
            root->controller.dummyGrabBody = dummy;
            root->controller.grabRefBody = grab;
            // root->controller.poseBody = ref;
            root->controller.right = info.right;
            root->controller.equalityID = eqID;

            controller.push_back(std::make_shared<Controller>(m,d,root,socket));
            // std::cout << "\t5" << std::endl;
        }

    }



    void updatePoses(bool full = false) {
        // Ensure kinematic computations are up-to-date
        // mj_forward(m, d);
    
        for (auto& [id, node] : nodes) {
            // Update body positions and orientations
            if (full || !(comp(node->pos, d->xpos + id * 3, 3) && comp(node->quat, d->xquat + id * 4, 4))) {
                mju_copy3(node->pos, d->xpos + id * 3);
                mju_copy4(node->quat, d->xquat + id * 4);
                node->dirty = true;
            }
    
            // Update geoms associated with the body
            for (auto& geom : node->geoms) {
                // FIXME meshes (and sdf visuals) have an offset applied to them which i dont know how to fix as of now
                // in most cases not sending pose information for those works fine
                if (geom.type == GeomType::MESH || geom.type == GeomType::SDF) {
                    continue;
                }
                mjtNum temp_q[4], temp_m[9];
                std::copy(d->geom_xmat + geom.geomid * 9, d->geom_xmat + (geom.geomid + 1) * 9, temp_m);
                mju_mat2Quat(temp_q, temp_m);
    
                mjtNum pos[3], quat[4];
                mju_copy3(pos, d->geom_xpos + geom.geomid * 3);
                mju_copy4(quat, temp_q);
    
                // // If the geom is a mesh, adjust for mesh offsets
                // if (geom.type == GeomType::MESH || geom.type == GeomType::SDF) {
                //     int dataid = m->geom_dataid[geom.geomid];
                //     mjtNum rel_pos[3], rel_quat[4], rel_inv[4];
                //     mju_copy3(rel_pos, m->mesh_pos + dataid * 3);
                //     mju_copy4(rel_quat, m->mesh_quat + dataid * 4);
    
                //     if (mju_normalize4(rel_quat) < 1e-6) {
                //         // No rotation offset; only subtract the translation offset
                //         mju_sub3(pos, pos, rel_pos);
                //     } else {
                //         // Compute inverse of the mesh rotation
                //         mju_negQuat(rel_inv, rel_quat);
                //         // Correct the geom’s orientation
                //         mju_mulQuat(quat, rel_inv, quat);
                //         // Correct the position: subtract the translation then rotate by the inverse rotation
                //         mjtNum temp_pos[3];
                //         mju_sub3(temp_pos, pos, rel_pos);
                //         mju_rotVecQuat(pos, temp_pos, rel_inv);
                //     }
                // }
    
                if (!(comp(geom.pos, pos, 3) && comp(geom.quat, quat, 4))) {
                    mju_copy3(geom.pos, pos);
                    mju_copy4(geom.quat, quat);
                    geom.dirty = true;
                }
            }
        }
    }


    // void updatePoses(bool full = false) {

    //     std::map<int,NodePtr>::iterator it;
    //     for (it = nodes.begin(); it != nodes.end(); it++){

            
    //         const int id = it->second->bodyid;
    //         // std::cout << it->second->name << " : "  << comp(it->second->pos,d->xpos + (id*3),3) << "|" << comp(it->second->quat,d->xquat + (id*4),4) << std::endl;
    //         if (full || (!(comp(it->second->pos,d->xpos + (id*3),3) && comp(it->second->quat,d->xquat + (id*4),4)))){
    //             mju_copy3(it->second->pos, d->xpos + (id*3));
    //             mju_copy4(it->second->quat, d->xquat + (id*4));
                
    //             it->second->dirty = true;
    //         }


    //         for (auto &geom : it->second->geoms){

    //             mjtNum temp_q[4];
    //             mjtNum temp_m[9];
    //             std::copy(
    //                 d->geom_xmat + (geom.geomid*9),
    //                 d->geom_xmat + (geom.geomid*9+8), 
    //                 temp_m
    //             );
    //             mjtNum pos[3],quat[4];

    //             mju_mat2Quat(temp_q, temp_m);
    //             mju_copy3(pos, d->geom_xpos + (geom.geomid * 3));
    //             mju_copy4(quat, temp_q);
                
    //             // If the geom is a mesh (or SDF), remove the mesh offset:
    //             if (geom.type == GeomType::MESH || geom.type == GeomType::SDF) {
    //                 int dataid = m->geom_dataid[geom.geomid];
    //                 mjtNum rel_pos[3],temp_pos[3],rel_quat[4],rel_inv[4];
    //                 mju_copy3(rel_pos, m->mesh_pos + dataid * 3);
    //                 mju_copy4(rel_quat, m->mesh_quat + dataid * 4);
                
    //                 // Check whether a rotation offset is present.
    //                 // (If no rotation was applied, we assume mesh_quat is near zero.)
    //                 if (mju_normalize4(rel_quat) < 1e-6) {
    //                     // No rotation offset; only subtract the translation offset.
    //                     mju_sub3(pos, d->geom_xpos + (geom.geomid * 3), rel_pos);
    //                 }
    //                 else {
    //                     // Compute inverse of the mesh rotation:
    //                     mju_negQuat(rel_inv, rel_quat);  // Inverse: q⁻¹ = -q for unit quaternions
    //                     // Correct the geom’s orientation:
    //                     mju_mulQuat(quat, rel_inv, temp_q);
    //                     // Correct the position: subtract the translation then rotate by the inverse rotation.
    //                     mju_sub3(temp_pos, d->geom_xpos + (geom.geomid * 3), rel_pos);
    //                     mju_rotVecQuat(pos, temp_pos, rel_inv);
    //                 }
    //                 // std::cout << geom.name << "\n\t" << pos[0] << "|" << pos[1] << "|" << pos[2];
    //                 // std::cout << "\n\t" << quat[3] << "|" << quat[0] << "|" << quat[1] << "|" << quat[2];
    //             }

    //             if (!(comp(geom.pos,pos,3) && comp(geom.quat,quat,4))){
    //                 mju_copy3(geom.pos , pos);
    //                 mju_copy4(geom.quat, quat);
    //                 geom.dirty = true;
    //             }
    //         }
    //     }
    // }

    bool has(const int id){
        auto it = nodes.find(id);
        return it != nodes.end();
    }

    NodePtr find(const std::string name){
        std::map<int,NodePtr>::iterator it; 
        for (it = nodes.begin(); it != nodes.end(); it++){
            if (it->second->name == name || it->second->full_name == name){
                return it->second;
                break;
            }
        }
        return nullptr;  
    }

    std::pair<NodePtr,Geom*> findAny(const std::string name) {
        std::map<int,NodePtr>::iterator it; 
        for (it = nodes.begin(); it != nodes.end(); it++){
            if (it->second->name == name || it->second->full_name == name){
                return std::make_pair(it->second,nullptr);
                break;
            }
            for (size_t i = 0; i < it->second->geoms.size(); ++i) {
                Geom* geom = &it->second->geoms[i];
                if (geom->name == name || geom->full_name == name){
                    return std::make_pair(nullptr,geom);
                    break;
                }

            }
        }
        return std::make_pair(nullptr,nullptr);     
    }

    NodePtr find(const int id){
        auto it = nodes.find(id);
        
        // Check if the key exists
        if (it != nodes.end()) {
            // Create and return a shared pointer to the map's value
            return it->second;
        } else {
            // If the key doesn't exist, return an empty shared pointer (nullptr)
            return nullptr;
        }
    }

    NodePtr add(const int id, mjtObj type){
        NodePtr node = std::make_shared<Node>();
        node->bodyid = id;
        node->type = type;
        node->name = getName(node);
        if (type == mjOBJ_BODY) {
            const int parentid = m->body_parentid[id];

            NodePtr parent = find(parentid);
            if (parent){
                node->parent = parent;
                parent->children.push_back(node);
            }
            else {
                node->root = true;
            }
            // else {std::cout << "cant find parent of id " << id <<std::endl;}
        }
        mju_copy3(node->pos, d->xpos + (id*3));
        mju_copy4(node->quat, d->xquat + (id*4));
        node->full_name =  getScopedName(node);
        nodes.emplace(id,node);
        return find(id);
    }

    vrsim::msgs::Scene sceneMsg() {
        // TODO make to pointers
        vrsim::msgs::Scene scene;
        NodePtr node = find(0);

        for (auto child : node->children){
            // socket->log("Working on child");
            // auto msg = body2model(child);
            // std::cout << "Woring on base model \n" << msg.DebugString();
            if (node->mocapController){continue;} 
            scene.add_models()->CopyFrom(body2model(child));
            // std::cout << "====================" << std::endl;
        }
        return scene;
    } 

    vrsim::msgs::PoseArray poseMsg() {
        vrsim::msgs::PoseArray poseArray;
        
        std::map<int,NodePtr>::iterator it;
        for (it = nodes.begin(); it != nodes.end(); it++){
            // TODO if dirty
            // if (it->second->name == "object_3"){
            //     std::cout <<"-------------\n"<<it->second->full_name << "\n" << 
            //         "x:" << it->second->local_pos[0] << "\n" <<
            //         "y:" << it->second->local_pos[0] << "\n" <<
            //         "z:" << it->second->local_pos[0] <<                  
            //         std::endl;                
            // }
            if (it->second->dirty){
                node2pose(poseArray.add_poses(),it->second);
                it->second->dirty = false;
            }
            for (auto &geom : it->second->geoms){
                if (geom.dirty){
                    geom2pose(poseArray.add_poses(), geom);
                    geom.dirty = false;
                }
            }
        }
        return poseArray;
    }

private:

    std::string objTypeString(mjtObj type){
        switch (type)
        {
        case mjOBJ_BODY:
            return "body";
        case mjOBJ_GEOM:
            return "geom";
        case mjOBJ_LIGHT:
            return "light";
        default:
            return "body";
        }
    }

    std::string getName(const int id, mjtObj type){
        const char* c_body= mj_id2name(m, type, id);
        std::string body_name = objTypeString(type) + "_" + std::to_string(id);
        if (c_body) {
            body_name = std::string(c_body);
        }
        return body_name;
    }

    std::string getScopedName(const NodePtr node) {
        std::vector<std::string> names;
        NodePtr current = node;
        // std::cout << "getting full name for " << node->name << std::endl;;
        // if (current->parent && current->parent->name == "world") {
        //     return current->name;
        // }
        while (current != nullptr) {
            if (current->name == "world"){break;}
            // std::cout << "-" << current->name ;
            names.push_back(current->name);
            current = current->parent;
        }
        // std::cout << std::endl;
        std::ostringstream oss;
        for (auto it = names.rbegin(); it != names.rend(); ++it) {
            if (it != names.rbegin()) {
                oss << "::";
            }
            // std::cout << *it << "::" << std::endl;
            oss << *it;
        }
        // std::cout << oss.str() << std::endl;
        // std::cout << std::endl << std::endl;

        return oss.str();
    }

    std::string getName(NodePtr node){
        return getName(node->bodyid, node->type);
    }

    void handleGeom(const int id){
        int bodyid = m->geom_bodyid[id];
        NodePtr node = find(bodyid);
        if (!node){return;}
        Geom geom;
        
        std::string name = node->name + "_geom_" + std::to_string(node->geoms.size());
        geom.name = name;//getName(id, mjOBJ_GEOM);


        geom.full_name = getScopedName(node) + "::"+ geom.name;
        geom.bodyid = bodyid;
        geom.geomid = id;

        if (m->geom_matid[geom.geomid] == -1){
            geom.has_rgba = true;
            geom.rgba[0] =  m->geom_rgba[geom.geomid*4 + 0];
            geom.rgba[1] =  m->geom_rgba[geom.geomid*4 + 1];
            geom.rgba[2] =  m->geom_rgba[geom.geomid*4 + 2];
            geom.rgba[3] =  m->geom_rgba[geom.geomid*4 + 3];
        }

        geom.size[0] = static_cast<float>(m->geom_size[id*3]);
        geom.size[1] = static_cast<float>(m->geom_size[id*3 +1]);
        geom.size[2] = static_cast<float>(m->geom_size[id*3 +2]);


        mjtNum temp_q[4];
        mjtNum temp_m[9];
        std::copy(
            d->geom_xmat + (geom.geomid*9),
            d->geom_xmat + (geom.geomid*9+8), 
            temp_m
        );

        mju_mat2Quat(temp_q,temp_m);
        
        mju_copy3(geom.pos , d->geom_xpos + (geom.geomid * 3));
        mju_copy4(geom.quat, temp_q);

        // TODO get contype and conaffinity if they are both 0 it is a visual only model
        // if they are not, than the geom needs to be created two times, 
        // ones for collision and ones for visual

        //  [size_x,size_y,size_z];
        switch (m->geom_type[id])
        {
        case mjGEOM_PLANE:
            geom.type = PLANE;
            break;
        case mjGEOM_SPHERE:
            geom.type = SPHERE;
            break;   
        case mjGEOM_CAPSULE:
            geom.type = CAPSULE;
            break;
        case mjGEOM_ELLIPSOID:
            geom.type = ELLIPSOID;
            break;
        case mjGEOM_CYLINDER:
            geom.type = CYLINDER;
            break;
        case mjGEOM_BOX:
            geom.type = BOX;
            break;
        case mjGEOM_MESH: {
            geom.type = MESH;
            int meshid = m->geom_dataid[id];
            int pathaddr = m->mesh_pathadr[meshid];
            // TODO get path length and retieve full mesh path
            int i = 0;
            std::string path = "";
            while (true){
                char c = m->paths[pathaddr+i];
                if (!c || c == '\0'){break;}
                path += c;
                i++;
            }
            geom.mesh = path;
            break;
            }
        case mjGEOM_SDF: {
            geom.type = SDF;
            int meshid = m->geom_dataid[id];
            int pathaddr = m->mesh_pathadr[meshid];
            // TODO get path length and retieve full mesh path
            int i = 0;
            std::string path = "";
            while (true){
                char c = m->paths[pathaddr+i];
                if (!c || c == '\0'){break;}
                path += c;
                i++;
            }
            geom.mesh = path;
            break;
            }
        default:
            std::cout << "unhandled mesh type" << std::endl;
            return;
        }

        // TODO define invisible collision group in world file
        if ((m->geom_contype[id] == 0 && m->geom_conaffinity[id] == 0)){
            // socket->log("Visual only model");
            geom.isVisualOnly = true;
        }
        else if (m->geom_group[id] != 0){
            // socket->log("Collision only model");
            geom.isCollisionOnly = true;
        }
        else {
            // socket->log("Both ");
            geom.double_geom = true;
            Geom mirror_geom = geom;
            geom.full_name += "_visusal";
            geom.isVisualOnly = true;
            mirror_geom.full_name += "_collision";
            mirror_geom.isCollisionOnly = true;
            node->geoms.push_back(mirror_geom);
        }
        node->geoms.push_back(geom);

        // =====================================================
        // // Debug Printing
        if (false){
            std::string t;
            switch (geom.type) {
                case PLANE: 
                    t= "PLANE";
                    break;
                case SPHERE:
                    t= "SPHERE";
                    break;
                case CAPSULE:
                    t= "CAPSULE";
                    break;
                case ELLIPSOID:
                    t= "ELLIPSOID";
                    break;
                case CYLINDER:
                    t= "CYLINDER";
                    break;
                case BOX: 
                    t= "BOX";
                    break;
                case MESH:
                    t= "MESH [" + geom.mesh + "]";
                    break;
                default: return;
            } 
            std::ostringstream oss;
            oss << "Geometry Information:" << std::endl;
            oss << "----------------------" << std::endl;
            oss << "Name:       " << geom.full_name << std::endl;
            oss << "Type:       " << t << std::endl;
            oss << "Size:       [" << geom.size[0] << ", " << geom.size[1] << ", " << geom.size[2] << "]" << std::endl;
            oss << "Material:   " << geom.material << std::endl;
            oss << "----------------------" << std::endl;
            std::cout << oss.str() << std::endl;
            // socket->log(oss.str());
            
        }
        // =====================================================
    }

    bool checkStatic(NodePtr root){
        // Condition for a static object, is that all bodies in the chain
        // have no joints. If even one has a joint it is not fully static and needs
        // to generate collisions shapes on the VR side
        int numjoints = m->body_jntnum[root->bodyid];
        bool is_static = numjoints == 0;
        for (auto child : root->children){
            is_static = is_static && checkStatic(child);
        }
        return is_static;
    }

    void recursiveSetStatic(NodePtr node, bool is_static){
        node->is_static = is_static;
        // if (is_static)
        //     std::cout << "Setting " << node->name << " static"<<std::endl;
        
        for(auto child : node->children){
            recursiveSetStatic(child,is_static);
        }
    }

    void onHandMsg(RouterMessagePtr msg){
        std::shared_ptr<HandState> data = std::make_shared<HandState>();
        if (data->ParseFromString(msg->data())) {
            for (auto c : controller){
                // TODO make filter when hand spawning is implemented
                if (c->clientid == data->userid()){
                }

                NodePtr target = nullptr;
                if (data->grabbing()){
                    // std::cout << "Grab: " << data->grabedobject() << std::endl;
                    std::pair<NodePtr,Geom*> obj = findAny(data->grabedobject());
                    if (obj.first != nullptr){
                        target = obj.first;
                    }
                    else if (obj.second != nullptr){
                        target = find(obj.second->bodyid);
                    }
                    // std::cout << "Target: " << target->full_name << std::endl;
                }
                // std::cout << "Grab Target: " << target << std::endl;
                c->onMsg(data, target);
            }
        }
    }

    void onSkeletonMsg(RouterMessagePtr msg){
        std::shared_ptr<SkeletonPose> data = std::make_shared<SkeletonPose>();
        if (data->ParseFromString(msg->data())) {
            for (auto bone : data->bones()){
                // std::cout << bone.name() << std::endl;
                
                // finding the mocap that is accociated with the bone
                NodePtr node = find(bone.name());
                if (node){
                    int id = m->body_mocapid[node->bodyid];
                    mjtNum pos[3];
                    mjtNum quat[4];
                    conv_2vec3(pos, bone.position());
                    conv_2quat(quat, bone.orientation());

                    mju_copy3(d->mocap_pos + 3*id, pos);
                    mju_copy4(d->mocap_quat + 4*id, quat);
                    // std::cout << "Found mocap for bone " << node->name << std::endl;
                }
                // else {
                //     std::cout << "Couldnt find bone " << std::endl;
                // }
            }
        }
    }

    std::chrono::time_point<std::chrono::system_clock> lastSendFullPose = std::chrono::high_resolution_clock::now();
    std::chrono::microseconds periodFullPose = std::chrono::microseconds(500000);

    bool initilized = false;

    std::shared_ptr<websockets::Websocket> socket;
    const mjModel* m; 
    mjData* d;

    std::map<int,std::shared_ptr<Node>> nodes;
    std::vector<std::shared_ptr<Controller>> controller;

};