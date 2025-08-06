#pragma once

#include <thread>
#include <chrono>
#include <iostream>

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include "Backbone/Backbone.hpp"

#include "google/protobuf/util/json_util.h"

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "HandState.pb.h"

#include "MsgConversionUtil.hpp"

#include <ignition/msgs.hh>
#include <gz/transport.hh>

#include <gz/msgs/entity_factory.pb.h>
#include <sdf/sdf.hh>

#include "MsgConversionUtil.hpp"

// implementation Checklist
// - [x] initilize
// - [x] isConnected
// - [x] deinitilize
// - [x] setPose
// - [x] setPoseArray
// - [x] createUser
// - [x] destroryUser
// - [x] setSkeletonPose
// - [x] publishSceneUpdate
// - [x] publishPoseUpdate
// - [x] publishPoseArrayUpdate

namespace Backbone {

void cb(const google::protobuf::Message &_msg,
        const gz::transport::MessageInfo &_info)
{
  std::cout << "Topic: [" << _info.Topic() << "]" << std::endl;
  std::cout << _msg.DebugString() << std::endl;
}

class GZSimInterface : public BaseBackbone {
public:

    GZSimInterface(std::shared_ptr<FileServer> fileServer , std::shared_ptr<WebSocketWrapper> socket) : BaseBackbone(fileServer, socket) {};

    std::string getName() {return "GZSim";}

    void initilize() override {

        is_physics_engine = true;

        // ----------------------------
        // Populate FileServer with all possible paths
        // ----------------------------

        m_fileServer->addPath("./interfaces/GZSim/models");
        m_fileServer->addPath("./interfaces/GZSim/plugins");

        std::vector<std::string> topics;
        node.TopicList(topics);
        for (auto t : topics) {
            if (t.rfind("/world", 0) == 0){
                std::string temp = t.substr(7, t.length());
                world = temp.substr(0,temp.find("/"));
                break;
            }
        }

        std::cout << "World: " << world << std::endl;

        if (!world.empty()){
            this->connectionStatus = true;
        }

        std::string topic;
        topic = "vrsim/dynamic_pose/info";
        if (!node.Subscribe<GZSimInterface, gz::msgs::Pose_V>(topic, &GZSimInterface::PoseInfoCallback, this))
        {
            std::cerr << "Error subscribing to topic [" << topic << "]" << std::endl;
        }

        topic = "vrsim/hand/get";
        if (!node.Subscribe<GZSimInterface, gz::msgs::StringMsg>(topic, &GZSimInterface::onHandStateCallback, this))
        {
            std::cerr << "Error subscribing to topic [" << topic << "]" << std::endl;
        }


        topic = "vrsim/hand/set";
        controllerPub = node.Advertise<gz::msgs::StringMsg>(topic);

        this->requestThread = std::thread(&GZSimInterface::requestLoop, this);
    }

    void deinitilize() override {
    }

    bool isConnected()  override {
        return this->connectionStatus;
    }

    void genericMsgCallback(UserConfigPtr user, RouterMessagePtr msg) override {
        // std::cout << "Received message on [" << msg->endpoint() << "] in server class " << std::endl;
    }

    void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        // if (msg->ask() == "SceneInfo") {
        //     std::shared_ptr<Response> responseMsg = std::make_shared<Response>();
        //     responseMsg->set_id(msg->id());
        //     responseMsg->set_type(msg->type());
        //     // lastSceneSerializedData is the SimInterfaces internaly safed data
        //     // this is updated when publishSceneUpdate is called
        //     responseMsg->set_answer(lastSceneSerializedData);
        //     RouterMessagePtr outMsg = std::make_shared<Router>();
        //     std::string data;
        //     responseMsg->SerializeToString(&data);
        //     outMsg->set_data(data);
        //     outMsg->set_endpoint("Response");
        //     m_manager->send(outMsg);
        // }
        // else if(msg->ask() == "InterfaceInfo") {

        // }
    }


    // Endpoint: "Pose/Set"
    void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg) override{
        // std::cout <<" Set Pose " << msg->DebugString() << std::endl;
        // poseModifyPub->Publish(ConvertVRSimPoseToGazeboPose(*msg));
    }

    // Endpoint: "PoseArray/Set"
    void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override{
        // for (const auto& pose : msg->poses()){
        //     poseModifyPub->Publish(ConvertVRSimPoseToGazeboPose(pose));
        // }
    }

    void userEnterVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        if (user->inVR) {return;}

        if (user->interactionType == SPECTATOR){return;}

        // gazebo::transport::PublisherPtr ptr = this->node->Advertise<gazebo::msgs::Pose_V>("~/"+std::to_string(user->ID)+"/body/set");
        // bodyPublisherMap.emplace(user->ID,ptr);

        std::string actorSDFRight = this->createHandSDF(user, "right", "RightHand.obj", true);
        gz::msgs::EntityFactory factoryMsgRight;
        factoryMsgRight.set_sdf(actorSDFRight);
        
        std::string actorSDFLeft = this->createHandSDF(user, "left","Hand_low_l.dae", true);
        gz::msgs::EntityFactory factoryMsgLeft;
        factoryMsgLeft.set_sdf(actorSDFLeft);

        // std::string bodySDF = this->createBodySDF(user);
        // gz::msgs::EntityFactory factoryMsgBody;
        // factoryMsgBody.set_sdf(bodySDF);

        bool result[3];
        gz::msgs::Boolean rep[3];
        unsigned int timeout = 5000;

        bool executed[3];

        // executed[0] = node.Request("/world/"+world+"/create",
        //     factoryMsgRight, timeout, rep[0], result[0]);
        
        // executed[1] = node.Request("/world/"+world+"/create",
        //     factoryMsgLeft, timeout, rep[1], result[1]);

        // executed[2] = node.Request("/world/"+world+"/create",
        //     factoryMsgBody, timeout, rep[2], result[2]);


        // this->factoryPub.Publish(factoryMsgRight);

        // this->factoryPub->Publish(factoryMsgBody);

    }

    void userExitVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        
        if (user->interactionType == SPECTATOR){return;}
        
        // if (!requestPub){
        //     return;
        // }

        // gazebo::msgs::Request deleteHandLeft;
        // deleteHandLeft.set_id(3);
        // deleteHandLeft.set_request("entity_delete");
        // deleteHandLeft.set_data("left_hand_" + std::to_string(user->ID));
        // requestPub->Publish(deleteHandLeft);

        // gazebo::msgs::Request deleteHandRight;
        // deleteHandRight.set_id(4);
        // deleteHandRight.set_request("entity_delete");
        // deleteHandRight.set_data("right_hand_" + std::to_string(user->ID));
        // requestPub->Publish(deleteHandRight);

        // gazebo::msgs::Request deleteBody;
        // deleteBody.set_id(5);
        // deleteBody.set_request("entity_delete");
        // deleteBody.set_data("body_" + std::to_string(user->ID));
        // requestPub->Publish(deleteBody);

        // bodyPublisherMap.erase(user->ID);
    }

    void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) override {
        msg->set_userid(user->ID);
        
        // std::cout << "Hand Message\n" << msg->DebugString() << std::endl;
        

        std::string output;
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
        gz::msgs::StringMsg out_msg;
        out_msg.set_data(output);
        if (controllerPub){
            controllerPub.Publish(out_msg);
        }
    }

    // Endpoint [Body/Set]
    void setBodyStateCallback(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        
        // gazebo::msgs::Pose_V outMsg = ConvertPoseArrayToGazebo(msg);
        // auto iter = bodyPublisherMap.find(user->ID);
        // if (iter != bodyPublisherMap.end() && iter->second) {
        //     iter->second->Publish(outMsg);
        // }
    };

    // TODO test if models are correctly removed when client disconnects
    void clientCloseConnectionCallback(UserConfigPtr user) override {
        // propagate close to vr/exit
        // this->userExitVRCallback(user, nullptr);
    };


    // Endpoint [Physics/Joint/Create]
    void createJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        // gazebo::msgs::GzString out_msg;
        // std::cout << "MSG:" <<msg->DebugString() << std::endl;
        // out_msg.set_data(msg->ask());
        // this->node->Publish("~/joint/create" , out_msg);
    };

    // Endpoint [Physics/Joint/Destroy]
    void destroyJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {

    };


    // void createUser(UserConfig user) override;
    // void destroryUser(UserConfig user) override;

private:
    bool connectionStatus = false;

    std::string world;

    gz::transport::Node node;

    gz::transport::Node::Publisher controllerPub;

    // // subscribers and publishers for getting Pose infos
    // gazebo::transport::SubscriberPtr responseSub;
    // gazebo::transport::SubscriberPtr poseUpdateSub;
    // gazebo::transport::PublisherPtr requestPub;
    // gazebo::msgs::Request request;

        
    // std::map<std::string,std::vector<std::string>> userModels;

    // // publisher to set poses
    // gazebo::transport::PublisherPtr poseModifyPub;
    
    // // publisher for factory messages

    // gazebo::transport::PublisherPtr controllerPub;
    // gazebo::transport::SubscriberPtr controllerSub;

    // std::map<int,gazebo::transport::PublisherPtr> bodyPublisherMap;

    const int waitTimeMilli = 1000;
    std::thread requestThread;
    bool _running;
    int knownModelCount = 0;

    void PoseInfoCallback(const gz::msgs::Pose_V &msg){
        std::shared_ptr<PoseArray> outMsg = std::make_shared<PoseArray>();
        for (const auto& gazeboPoseMsg : msg.pose()){
            convert(outMsg->add_poses(),gazeboPoseMsg);
        }
        publishPoseArrayUpdate(outMsg);
        // std::cout << outMsg->DebugString() << std::endl;
    }

    void onHandStateCallback(const gz::msgs::StringMsg& msg){
        std::string data = msg.data();
        // std::cout << "Hand message " << std::endl;
        // std::cout << "==========================" << std::endl;
        HandState rawMsg;
        google::protobuf::util::JsonStringToMessage(data, &rawMsg);
        std::shared_ptr<HandState> outMsg = std::make_shared<HandState>(rawMsg);
        publishGenerelHandUpdate(outMsg, false);
        // std::cout << outMsg->pose().position().DebugString() << std::endl; 
        if (outMsg->right()) {publishRightHandUpdate(outMsg, false);}
        else {publishLeftHandUpdate(outMsg, false);}

    }

    // request loop handels periodic request of full scene data
    void requestLoop() {
        _running = true;
        while(_running){
            bool executed{false};
            bool result{false};
            unsigned int timeout{5000};
            std::string topic = "vrsim/scene/info";
            gz::msgs::Scene res;
            executed = node.Request(topic, timeout, res, result);
            // std::cout << "Publishing request" << std::endl;
            // std::cout << "sleeping for " << sleep_duration <<  std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(waitTimeMilli));
    
            
            std::shared_ptr<Scene> sceneMsg = std::make_shared<Scene>();
            // std::shared_ptr<PoseArray> PoseArrayMsg = std::make_shared<PoseArray>();

            for (const auto& gModel : res.model()){
                // std::cout << "===================" << std::endl;
                // std::cout << gModel.DebugString() << std::endl;
                auto model = sceneMsg->add_models();
                model->set_name(gModel.name());
                convert(model,gModel);
            }
            // for (const auto& gazeboLight : GZSceneMsg->light()){
            //     sceneMsg->add_lights()->CopyFrom(ParseLight(gazeboLight));
            // }
            // std::cout << "Sending SceneMsg" << std::endl;
            const int numModels = sceneMsg->models_size();
            // if ((numModels > 0) && (numModels != knownModelCount)) {
            // std::cout << sceneMsg->DebugString() << std::endl;
            this->publishSceneUpdate(sceneMsg);
        }
    }

    std::string createHandSDF(UserConfigPtr user, const std::string hand,const  std::string actorModel, bool attachPlugins){
        
        sdf::SDF sdf;
        std::string full_name = "vrsim_controller_" + hand + "_" + std::to_string(user->ID);
        
        std::string f = m_fileServer->findDirectory(hand+"_hand") / "model.sdf";
        std::string fileContent = m_fileServer->read(f); 

        // std::cout <<"C: "<< fileContent << std::endl;

        // std::string pluginPath = m_fileServer->findFile("libGazeboClassicControllerPlugin.so");
        sdf.SetFromString(fileContent);    

        // Change name to user id
        sdf::ElementPtr model = sdf.Root()->FindElement("model");
        model->GetAttribute("name")->SetFromString(full_name);
        
        // Change collision topic to user id
        sdf::ElementPtr contact = model->FindElement("link")->FindElement("sensor")->FindElement("contact")->FindElement("topic");
        contact->Set("~/"+full_name+"/contact");

        // Change plugin to user id
        // sdf::ElementPtr plugin = model->FindElement("plugin");
        // plugin->GetAttribute("filename")->SetFromString(pluginPath);
        // plugin->FindElement("ID")->Set(std::to_string(user->ID));
        // plugin->FindElement("Hand")->Set(hand);

        // plugin->FindElement("maxForce")->Set("3.0");

        return sdf.ToString();
    };

    std::string createBodySDF(UserConfigPtr user){
        sdf::SDF sdf;
        std::string full_name = "vrsim_body_" + std::to_string(user->ID);
        std::string f = m_fileServer->findDirectory("body_collision") / "model.sdf";
        std::string fileContent = m_fileServer->read(f);
        sdf.SetFromString(fileContent);     

        // std::cout << "Creating " << full_name << " Model" << std::endl;
        sdf::ElementPtr model = sdf.Root()->FindElement("model");
        model->GetAttribute("name")->SetFromString(full_name);

        // sdf::ElementPtr plugin = model->FindElement("plugin");
        // std::string pluginPath = m_fileServer->findFile("libGazeboClassicBodyPlugin.so");
        // plugin->GetAttribute("filename")->SetFromString(pluginPath);
        // plugin->FindElement("ID")->Set(std::to_string(user->ID));

        sdf::ElementPtr sdfLink = model->GetFirstElement();

        // FIXME some pointer problem here
        // for (int i = 0 ; i < 6 ; i++) {
        //     sdfLink = sdfLink->GetNextElement();
        //     sdf::ElementPtr contact = sdfLink->FindElement("sensor")->FindElement("contact")->FindElement("topic");
        //     contact->Set("~/"+full_name+"/contact");
            // std::cout << sdfLink->GetAttribute("filename") << std::endl;
        // }
        return sdf.ToString();
    };

    void loadWorldPlugin(std::string name, std::string filename) {
        // sdf::SDF sdf;
        // std::string _filename = m_fileServer->findFile("libGazeboClassicPayloadPlugin.so");
        //         // <visual name ='visual'>\
        //         //     <geometry>\
        //         //     <sphere><radius>0.5</radius></sphere>\
        //         //     </geometry>\
        //         // </visual>\
        
        // sdf.SetFromString(
        // "<sdf version ='1.4'>\
        //     <model name ='payload'>\
        //         <plugin name= 'payload_plugin' filename= '"+_filename+"'>\
        //             <pname>"+name+"</pname>\
        //             <pfilename>"+filename+"</pfilename>\
        //         </plugin>\
        //         <pose>1 0 0 0 0 0</pose>\
        //         <link name ='link'>\
        //         </link>\
        //     </model>\
        //     </sdf>");
        // gazebo::msgs::Factory payloadMsg;
        // payloadMsg.set_sdf(sdf.ToString());
        // this->factoryPub->Publish(payloadMsg);

    }
};

}