#pragma once

#include <mujoco/mjmodel.h>
#include <mujoco/mjdata.h>
#include <mujoco/mjspec.h>
#include <mujoco/mujoco.h>
#include <iostream>

#include <regex>

#include "../Socket/Socket.hpp"
#include "../SceneTree/Node.hpp"
#include "../SceneTree/ConversionUtils.hpp"

#include "HandState.pb.h"

struct isControllerInfo {
    NodePtr controllerNode = nullptr;
    bool isController = false;
    bool right;
    std::string secondaryBody;
    int clientid;
};

class Controller{
public:

    static isControllerInfo isController(std::string name) {
        isControllerInfo info;

        std::vector<std::string> tokens;
        size_t pos = 0;
        std::string token;
        std::string delimiter = "_";
        while ((pos = name.find(delimiter)) != std::string::npos) {
            token = name.substr(0, pos);
            tokens.push_back(token);
            name.erase(0, pos + delimiter.length());
        }
        tokens.push_back(name);


        if (tokens[0] != "vrsim"){
            return info;
        }

        // FIXME tokens[1] should be index now

        if (tokens[2] != "controller"){
            return info;
        }

        if (tokens[3] != "left" && tokens[3] != "right"){
            return info;
        }

        // only looking for mocap and secondary body is always collision 
        if (tokens[4] != "mocap"){
            return info;
        }

        info.isController = true;
        info.right = (tokens[3] == "left") ? false : true;
        info.secondaryBody = "vrsim_"+tokens[1]+"_controller_" + tokens[3] + "_collision";
        info.clientid = stoi(tokens[1]);

        return info;
    }

    int clientid;
    Controller(const mjModel* m,mjData* d, NodePtr node, std::shared_ptr<websockets::Websocket> socket) :m(m),d(d),mocapBody(node),socket(socket) {

        clientid = node->controller.clientID;   
        right = node->controller.right;

        collisionBody = node->controller.collisionBody;
        dummyBody = node->controller.dummyGrabBody;
        grabRefBody = node->controller.grabRefBody;

        grabedBody = dummyBody;

        

        // std::cout << m->body_pos[3*node->bodyid] << std::endl;

        // m->body_pos[node->bodyid*3+0] = collisionBody->pos[0];
        // m->body_pos[node->bodyid*3+1] = collisionBody->pos[1];
        // m->body_pos[node->bodyid*3+2] = collisionBody->pos[2];
        // m->body_quat[collisionBody->bodyid*4+0] = node->quat[0];
        // m->body_quat[collisionBody->bodyid*4+1] = node->quat[1];
        // m->body_quat[collisionBody->bodyid*4+2] = node->quat[2];
        // m->body_quat[collisionBody->bodyid*4+3] = node->quat[3];

        mocapID = m->body_mocapid[node->bodyid];

        equalityID = node->controller.equalityID;

        endpoint = "Hand/Left/Get";
        if (right){endpoint = "Hand/Right/Get";}

        std::cout << "Controller " << node->full_name << ":" << std::endl;
        std::cout << "\tUser ID  \t" << clientid << std::endl;
        std::cout << "\tCollision\t" << collisionBody->full_name<< std::endl;
        std::cout << "\tDummy    \t" << dummyBody->full_name << std::endl;
        std::cout << "\tEQ Id\t" << equalityID << std::endl;
        std::cout << "\tMocap Id\t" << mocapID << std::endl;
        std::cout << "\tEndpoint\t" << endpoint << std::endl;
        std::cout << "-----------------------" << std::endl;

        grabbing = false;

    }
    
    bool isGrabbing(){return grabbing;}

    void onMsg(std::shared_ptr<HandState> msg, NodePtr msgBody){
        if (msg->right() != right || msg->userid() != clientid) {return;}
    
        mjtNum pos[3];
        mjtNum quat[4];
        conv_2vec3(pos, msg->pose().position());
        conv_2quat(quat, msg->pose().orientation());

        d->mocap_pos[mocapID*3 + 0] = pos[0];
        d->mocap_pos[mocapID*3 + 1] = pos[1];
        d->mocap_pos[mocapID*3 + 2] = pos[2];
        d->mocap_quat[mocapID*4 + 0] = quat[0];
        d->mocap_quat[mocapID*4 + 1] = quat[1];
        d->mocap_quat[mocapID*4 + 2] = quat[2];
        d->mocap_quat[mocapID*4 + 3] = quat[3];

        // Early exit, after this is the grab logic

        // std::cout << "["<<grabbing<<"|"<<msg->grabbing()<<"]"<<std::endl;

        if(grabbing && !msg->grabbing()){
            // std::cout << "Ungrabbing " << grabedBody->name << std::endl;
            grabbing = false;
            unGrab();
        }
        else if (!grabbing && msgBody){

            setGrab(msgBody);
            grabbing = true;
            std::cout << "Grabbing:" << msgBody->full_name << std::endl;
            // check dist and check anchor?
            
        }
    }
    
    void resetData(int eqIdD){
        mjtNum *data = m->eq_data + mjNEQDATA*eqIdD;
        mju_zero3(data);
        mju_zero3(data+3);
        mju_zero4(data+6);
        data[6] = 1;
    }

    void setGrab(NodePtr node){
        grabedBody = node;
        moveNode(node->pos,node->quat);
        int grabID = node->bodyid;
        m->eq_obj2id[equalityID] = grabID;

        d->efc_vel[equalityID] = 0;
        for (int dofID = 0; dofID < m->nv; dofID++){
            if (m->dof_bodyid[dofID] == grabedBody->bodyid){
                d->qvel[dofID] = 0;
            }
        }
    }

    void unGrab(){
        std::cout << "Ungrab" << std::endl;
        grabedBody = dummyBody;
        int grabID = dummyBody->bodyid;
        m->eq_obj2id[equalityID] = grabID;
        mju_zero3(m->body_pos + (grabRefBody->bodyid*3));
        mju_zero4(m->body_quat + (grabRefBody->bodyid*4));
        m->body_quat[grabRefBody->bodyid*4] = 1;
    }

    void moveNode(mjtNum pt[3], mjtNum qt[4]){
        int sel = grabRefBody->bodyid;
        
        mjtNum p1[3],p2[3];
        mjtNum q1[4],q2[4];
        mju_copy3(p1,collisionBody->pos);
        mju_copy3(p2,grabRefBody->pos);
        mju_copy4(q1,collisionBody->quat);
        mju_copy4(q2,grabRefBody->quat);

        // relative pos (refpos) = q2^-1 * (pt - p2)
        // relative quat (refquat) = q2^-1 * qt

        mjtNum p2t[3];
        mju_sub3(p2t, pt, p2);

        mjtNum nq2[4];
        mju_negQuat(nq2, q2);
        mjtNum refpos[3];
        mju_rotVecQuat(refpos, p2t, nq2);
        
        mjtNum refquat[4];
        mju_mulQuat(refquat, nq2, qt);
        mju_copy3(
            m->body_pos + sel * 3,
            refpos
        );
        mju_copy4(
            m->body_quat + sel * 4,
            refquat
        );

    }

    void update() {

        std::shared_ptr<HandState> msg = std::make_shared<HandState>();
        
        msg->set_right(right);
        msg->set_userid(clientid);
        msg->set_skeleton_null(true);

        conv_2msg(
            dummyBody->pos,
            msg->mutable_pose()->mutable_position()
        );
        conv_2msg(
            dummyBody->quat,
            msg->mutable_pose()->mutable_orientation()
        );

        if (this->grabbing) {
            NodePtr grab = grabedBody;
            msg->set_grabbing(true);
            msg->set_grabedobject(grab->full_name);
            conv_2msg(
                grab->pos,
                msg->mutable_anchor()->mutable_position()
            );
            conv_2msg(
                grab->quat,
                msg->mutable_anchor()->mutable_orientation()
            );            
        }

        // std::cout << "\tCollision\t" << collisionBody->bodyid<< std::endl;


        RouterMessagePtr routerMsg = std::make_shared<Router>();
        std::string data;
        msg->SerializeToString(&data);
        routerMsg->set_data(data);
        routerMsg->set_endpoint(endpoint);
        routerMsg->set_clientid(0);

        // if (right){
        //     std::cout << collisionBody->quat[0] << "|" << collisionBody->quat[1] << "|" << collisionBody->quat[2] << "|" << collisionBody->quat[3] << std::endl; 
        //     std::cout << msg->pose().orientation().DebugString() << std::endl;
        //     std::cout << "---" << std::endl;
        // }
        // std::cout << msg->DebugString() << std::endl;
        socket->send(routerMsg);
    }

    void fillMsg(HandState* msg) {

        msg->set_right(right);
        msg->set_userid(clientid);
        msg->set_skeleton_null(true);

        conv_2msg(
            dummyBody->pos,
            msg->mutable_pose()->mutable_position()
        );
        conv_2msg(
            dummyBody->quat,
            msg->mutable_pose()->mutable_orientation()
        );
        if (this->grabbing) {
            NodePtr grab = grabedBody;
            msg->set_grabbing(true);
            msg->set_grabedobject(grab->full_name);
            conv_2msg(
                grab->pos,
                msg->mutable_anchor()->mutable_position()
            );
            conv_2msg(
                grab->quat,
                msg->mutable_anchor()->mutable_orientation()
            );            
        }
    }

private:

    bool _processGrab;

    bool grabbing;
    NodePtr grabedBody;

    int mocapID;
    bool right;
    
    std::string endpoint;

    int equalityID;

    NodePtr collisionBody;
    NodePtr poseBody;
    NodePtr mocapBody;
    NodePtr dummyBody;
    NodePtr grabRefBody;

    std::shared_ptr<websockets::Websocket> socket;


    const mjModel* m; 
    mjData* d;

};