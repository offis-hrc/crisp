#pragma once

#include <thread>
#include <chrono>
#include <iostream>

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"

#include "Backbone/Backbone.hpp"

#include <gazebo/transport/transport.hh>
#include <gazebo/msgs/msgs.hh>
#include <gazebo/gazebo_client.hh>

#include <sdf/sdf.hh>
#include <sdf/Actor.hh>

#include "google/protobuf/util/json_util.h"

#include "Pose.pb.h"
#include "Router.pb.h"
#include "Skeleton.pb.h"
#include "Scene.pb.h"
#include "Model.pb.h"
#include "HandState.pb.h"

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

class GazeboClassicInterface : public BaseBackbone {
public:

    GazeboClassicInterface(std::shared_ptr<FileServer> fileServer , std::shared_ptr<WebSocketWrapper> socket) : BaseBackbone(fileServer, socket){};

    std::string getName() {return "Gazebo-Classic";}

    void initilize() override {

        is_physics_engine = true;

        // ----------------------------
        // Populate FileServer with all possible paths
        // ----------------------------

        m_fileServer->addPath("./interfaces/GazeboClassic/models");
        m_fileServer->addPath("./interfaces/GazeboClassic/plugins");
        // find the current gazebo version
        m_fileServer->addPath("/usr/share/gazebo-11/");

        // std::cout << "Path to my model : " << m_fileServer->findDirectory("left_hand") << std::endl; 

        const char* gazebo_model_path =  std::getenv("GAZEBO_MODEL_PATH");
        if (gazebo_model_path != NULL) {
            m_fileServer->addPath(gazebo_model_path);
        }
        const char* gazebo_plugin_path =  std::getenv("GAZEBO_PLUGIN_PATH");
        if (gazebo_plugin_path != NULL) {
            m_fileServer->addPath(gazebo_plugin_path);
        }
        
        // TODO add ros workspace

        
        // ----------------------------
        // Connecting to the Gazebo-Classic and creating a transport node
        // ----------------------------
        int attempts = 0;
        this->connectionStatus = false;
        while (!this->connectionStatus && attempts < 10) {
            try {
                // Initialize the Gazebo client
                this->connectionStatus = gazebo::client::setup();
            } catch (const std::exception& e) {
                gazebo::common::Time::MSleep(200);
                std::cout << "Failed to connect to Gazebo Classic Simulation\n" << 
                            "Retrying connection, attempt [" << attempts << "]" << std::endl;
            }
            attempts++;
        }

        this->node.reset(new gazebo::transport::Node());
        this->node->Init();

        std::cout  << "Connected to Gazebo Classic Backbone" << std::endl;
    
        this->responseSub = this->node->Subscribe("~/response", &GazeboClassicInterface::ResponseCallback, this);
        this->poseUpdateSub = this->node->Subscribe("~/pose/info", &GazeboClassicInterface::PoseInfoCallback, this);
        // this->poseUpdateSub = this->node->Subscribe("~/pose/local/info", &GazeboClassicInterface::PoseInfoCallback, this);

        request.set_id(1);
        // TODO change to scene ?
        request.set_request("scene_info");

        this->requestPub = this->node->Advertise<gazebo::msgs::Request>("~/request");
        this->poseModifyPub = this->node->Advertise<gazebo::msgs::Pose>("~/pose/modify");
        this->factoryPub = this->node->Advertise<gazebo::msgs::Factory>("~/factory");
        
        this->controllerPub = this->node->Advertise<gazebo::msgs::GzString>("~/hand/set");
        this->controllerSub = this->node->Subscribe("~/hand/get", &GazeboClassicInterface::onHandStateCallback, this);

        this->requestThread = std::thread(&GazeboClassicInterface::requestLoop, this);
        // this->bodyPub = this->node->Advertise<gazebo::msgs::Pose_V>("~/body/set");


        // Create the world plugin for physics interaction
        // std::string pluginPath = m_fileServer->findFile("libGazeboClassicPhysicsInterfacePlugin.so");
        // this->loadWorldPlugin("PhysicsInterface",pluginPath);

    }

    void deinitilize() override {
        gazebo::client::shutdown();
    }

    bool isConnected()  override {
        return this->connectionStatus;
    }

    void genericMsgCallback(UserConfigPtr user, RouterMessagePtr msg) override {
        // std::cout << "Received message on [" << msg->endpoint() << "] in server class " << std::endl;
    }

    void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        if (msg->ask() == "SceneInfo") {
            std::shared_ptr<Response> responseMsg = std::make_shared<Response>();
            responseMsg->set_id(msg->id());
            responseMsg->set_type(msg->type());
            // lastSceneSerializedData is the SimInterfaces internaly safed data
            // this is updated when publishSceneUpdate is called


            std::string sceneData;
            msgScene->SerializeToString(&sceneData);

            responseMsg->set_answer(sceneData);
            RouterMessagePtr outMsg = std::make_shared<Router>();
            std::string data;
            responseMsg->SerializeToString(&data);
            outMsg->set_data(data);
            outMsg->set_endpoint("Response");
            this->send(outMsg,"Response");
        }
        else if(msg->ask() == "InterfaceInfo") {

        }
    }

    // Endpoint: "Skeleton/Set"
    std::map<std::string,gazebo::transport::PublisherPtr> actorPublisherMap;
    void setSkeletonPose(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) override {
        // std::cout << "got skeleton message" << std::endl;

        gazebo::msgs::Pose_V pose_v;
        for (const auto& bone : msg->bones()) {
            gazebo::msgs::Pose* newPose = pose_v.add_pose();
            newPose->mutable_position()->set_x(bone.position().x());
            newPose->mutable_position()->set_y(bone.position().y());
            newPose->mutable_position()->set_z(bone.position().z());
            newPose->mutable_orientation()->set_x(bone.orientation().x());
            newPose->mutable_orientation()->set_y(bone.orientation().y());
            newPose->mutable_orientation()->set_z(bone.orientation().z());
            newPose->mutable_orientation()->set_w(bone.orientation().w());
            newPose->set_name(bone.bone()); // Set the name to "bone_name"
            newPose->set_id((int)bone.global()); // ID is used as [bool] global, 1 for global pose and 0 for local
        }

        auto iter = actorPublisherMap.find(msg->model());
        if (iter == actorPublisherMap.end()){
            std::cout << "Adding Skeleton Publisher for [" << msg->model()<<"]" << std::endl;
            gazebo::transport::PublisherPtr ptr = this->node->Advertise<gazebo::msgs::Pose_V>("~/"+msg->model()+"/Skeleton/Set");
            actorPublisherMap.emplace(msg->model(),ptr);
            ptr->Publish(pose_v);
        }
        else {
            if (!iter->second->HasConnections()){
                std::cout << "No connections on topic [" << iter->second->GetTopic() << "]" << std::endl;
            }
            // else {
            //     std::cout  << "Connections on topic [" << iter->second->GetRemoteSubscriptionCount() <<"]" << std::endl;
            // }
            iter->second->Publish(pose_v);
        }

    }

    // Endpoint: "Pose/Set"
    void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg) override{
        // std::cout <<" Set Pose " << msg->DebugString() << std::endl;
        poseModifyPub->Publish(ConvertVRSimPoseToGazeboPose(*msg));
    }

    // Endpoint: "PoseArray/Set"
    void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override{
        for (const auto& pose : msg->poses()){
            poseModifyPub->Publish(ConvertVRSimPoseToGazeboPose(pose));
        }
    }

    void userEnterVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        if (user->inVR) {return;}

        if (user->interactionType == SPECTATOR){return;}

        gazebo::transport::PublisherPtr ptr = this->node->Advertise<gazebo::msgs::Pose_V>("~/"+std::to_string(user->ID)+"/body/set");
        bodyPublisherMap.emplace(user->ID,ptr);

        // TODO make sdf model files 
        std::string actorSDFRight = this->createHandSDF(user, "right", "RightHand.obj", true);
        gazebo::msgs::Factory factoryMsgRight;
        factoryMsgRight.set_sdf(actorSDFRight);
        this->factoryPub->Publish(factoryMsgRight);

        std::string actorSDFLeft = this->createHandSDF(user, "left","Hand_low_l.dae", true);
        gazebo::msgs::Factory factoryMsgLeft;
        factoryMsgLeft.set_sdf(actorSDFLeft);
        this->factoryPub->Publish(factoryMsgLeft);

        std::string bodySDF = this->createBodySDF(user);
        gazebo::msgs::Factory factoryMsgBody;
        factoryMsgBody.set_sdf(bodySDF);
        this->factoryPub->Publish(factoryMsgBody);

    }

    void userExitVRCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        
        if (user->interactionType == SPECTATOR){return;}
        
        if (!requestPub){
            return;
        }

        gazebo::msgs::Request deleteHandLeft;
        deleteHandLeft.set_id(3);
        deleteHandLeft.set_request("entity_delete");
        deleteHandLeft.set_data("left_hand_" + std::to_string(user->ID));
        requestPub->Publish(deleteHandLeft);

        gazebo::msgs::Request deleteHandRight;
        deleteHandRight.set_id(4);
        deleteHandRight.set_request("entity_delete");
        deleteHandRight.set_data("right_hand_" + std::to_string(user->ID));
        requestPub->Publish(deleteHandRight);

        gazebo::msgs::Request deleteBody;
        deleteBody.set_id(5);
        deleteBody.set_request("entity_delete");
        deleteBody.set_data("body_" + std::to_string(user->ID));
        requestPub->Publish(deleteBody);

        bodyPublisherMap.erase(user->ID);
    }

    void setHandStateCallback(UserConfigPtr user, std::shared_ptr<HandState> msg) override {
        msg->set_userid(user->ID);
        
        // std::cout << "Hand Message\n" << msg->DebugString() << std::endl;
        

        std::string output;
        google::protobuf::util::JsonPrintOptions options;
        options.always_print_primitive_fields = true;
        google::protobuf::util::MessageToJsonString(*msg,&output,options);
        gazebo::msgs::GzString out_msg;
        out_msg.set_data(output);
        if (controllerPub){
            controllerPub->Publish(out_msg);
        }
    }

    // Endpoint [Body/Set]
    void setBodyStateCallback(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        
        gazebo::msgs::Pose_V outMsg = ConvertPoseArrayToGazebo(msg);
        auto iter = bodyPublisherMap.find(user->ID);
        if (iter != bodyPublisherMap.end() && iter->second) {
            iter->second->Publish(outMsg);
        }
    };

    // TODO test if models are correctly removed when client disconnects
    void clientCloseConnectionCallback(UserConfigPtr user) override {
        // propagate close to vr/exit
        this->userExitVRCallback(user, nullptr);
    };


    // Endpoint [Physics/Joint/Create]
    void createJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        gazebo::msgs::GzString out_msg;
        std::cout << "MSG:" <<msg->DebugString() << std::endl;
        out_msg.set_data(msg->ask());
        this->node->Publish("~/joint/create" , out_msg);
    };

    // Endpoint [Physics/Joint/Destroy]
    void destroyJointCallback(UserConfigPtr user, std::shared_ptr<Request> msg) override {

    };


    // void createUser(UserConfig user) override;
    // void destroryUser(UserConfig user) override;

private:
    bool connectionStatus = false;
    gazebo::transport::NodePtr node;


    // subscribers and publishers for getting Pose infos
    gazebo::transport::SubscriberPtr responseSub;
    gazebo::transport::SubscriberPtr poseUpdateSub;
    gazebo::transport::PublisherPtr requestPub;
    gazebo::msgs::Request request;

        
    // std::map<std::string,std::vector<std::string>> userModels;

    // publisher to set poses
    gazebo::transport::PublisherPtr poseModifyPub;
    
    // publisher for factory messages
    gazebo::transport::PublisherPtr factoryPub;

    gazebo::transport::PublisherPtr controllerPub;
    gazebo::transport::SubscriberPtr controllerSub;

    std::map<int,gazebo::transport::PublisherPtr> bodyPublisherMap;

    const int waitTimeMilli = 1000;
    std::thread requestThread;
    bool _running;
    int knownModelCount = 0;

    // callbacks
    void PoseInfoCallback(ConstPosesStampedPtr& msg){
        // std::cout << msg->DebugString() << std::endl;
        std::shared_ptr<PoseArray> outMsg = std::make_shared<PoseArray>();
        for (const auto& gazeboPoseMsg : msg->pose()){
            std::shared_ptr<Pose> VRSimPoseMsg = std::make_shared<Pose>();
            VRSimPoseMsg->set_name(gazeboPoseMsg.name());
            // Set position
            VRSimPoseMsg->mutable_position()->set_x(gazeboPoseMsg.position().x());
            VRSimPoseMsg->mutable_position()->set_y(gazeboPoseMsg.position().y());
            VRSimPoseMsg->mutable_position()->set_z(gazeboPoseMsg.position().z());

            // Set orientation
            VRSimPoseMsg->mutable_orientation()->set_x(gazeboPoseMsg.orientation().x());
            VRSimPoseMsg->mutable_orientation()->set_y(gazeboPoseMsg.orientation().y());
            VRSimPoseMsg->mutable_orientation()->set_z(gazeboPoseMsg.orientation().z());
            VRSimPoseMsg->mutable_orientation()->set_w(gazeboPoseMsg.orientation().w());

            // TODO add single publish for poseUpdate
            // publishPoseUpdate(VRSimPoseMsg);
            outMsg->add_poses()->CopyFrom(*VRSimPoseMsg);
        }
        publishPoseArrayUpdate(outMsg);
    }

    void ResponseCallback(ConstResponsePtr& msg) {
    std::shared_ptr<gazebo::msgs::Scene> GZSceneMsg = std::make_shared<gazebo::msgs::Scene>();
    
    if (!GZSceneMsg->ParsePartialFromString (msg->serialized_data())){
        // std::cout << "Failed to parse Message" << std::endl;
    }
    
    std::shared_ptr<Scene> sceneMsg = std::make_shared<Scene>();
    // std::shared_ptr<PoseArray> PoseArrayMsg = std::make_shared<PoseArray>();

    for (const auto& gazeboModel : GZSceneMsg->model()){
        // std::cout << "---------------" << std::endl;
        // std::cout << gazeboModel.DebugString() << std::endl; 
        // FIXME fix for bloated actors, check if an ::actor_pose link exits
        // than only send the actor_pose::actor_visual
        // for (const auto& link : gazeboModel.link(0)){
        
        if (gazeboModel.link_size() > 0 && gazeboModel.link(0).name().compare("actor_pose") == 0){
            std::cout << "found actor in " << gazeboModel.link(0).name() <<  "  " << gazeboModel.link(0).name().compare("actor_pose") << std::endl;
            Model model = ConvertGazeboLinkToModel(gazeboModel.link(0));
            model.set_name(gazeboModel.name());
            sceneMsg->add_models()->CopyFrom(model);
        }
        else {
            // std::cout << gazeboModel.name() << "  --  " << gazeboModel.is_static() << std::endl;
            sceneMsg->add_models()->CopyFrom(ConvertGazeboModelToVRSim(gazeboModel));
        }
    // std::cout << "Sending SceneMsg" << std::endl;
    }

    for (const auto& gazeboLight : GZSceneMsg->light()){
        sceneMsg->add_lights()->CopyFrom(ParseLight(gazeboLight));
    }

    const int numModels = sceneMsg->models_size();
    // if ((numModels > 0) && (numModels != knownModelCount)) {
    this->publishSceneUpdate(sceneMsg);
    // knownModelCount = sceneMsg->models_size();
    // std::cout << sceneMsg->DebugString() << std::endl;
        // std::cout << "New number of Models, world potentialy updated" << std::endl;
    // }
}


    void onHandStateCallback(ConstGzStringPtr& msg){
        std::string data = msg->data();
        // std::cout << "==========================" << std::endl;
        HandState rawMsg;
        google::protobuf::util::JsonStringToMessage(data, &rawMsg);
        std::shared_ptr<HandState> outMsg = std::make_shared<HandState>(rawMsg);
        publishGenerelHandUpdate(outMsg);
        
        if (outMsg->right()) {publishRightHandUpdate(outMsg);}
        else {publishLeftHandUpdate(outMsg);}

    }

    // request loop handels periodic request of full scene data
    void requestLoop() {
        _running = true;
        while(_running){
            requestPub->Publish(request);
            // std::cout << "Publishing request" << std::endl;
            // std::cout << "sleeping for " << sleep_duration <<  std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(waitTimeMilli));
        }
    }

    std::string createHandSDF(UserConfigPtr user, const std::string hand,const  std::string actorModel, bool attachPlugins){
        // sdf::ElementPtr actorPtr = std::make_shared<sdf::Element>();
        sdf::SDF sdf;
        std::string full_name = hand+"_hand_" + std::to_string(user->ID);
        std::string dir = m_fileServer->findDirectory(hand+"_hand") / "model.sdf";
        std::string fileContent = m_fileServer->read(dir); 
        std::string pluginPath = m_fileServer->findFile("libGazeboClassicControllerPlugin.so");
        sdf.SetFromString(fileContent);        
        // Change name to user id
        sdf::ElementPtr model = sdf.Root()->FindElement("model");
        model->GetAttribute("name")->SetFromString(full_name);
        
        // Change collision topic to user id
        sdf::ElementPtr contact = model->FindElement("link")->FindElement("sensor")->FindElement("contact")->FindElement("topic");
        contact->Set("~/"+full_name+"/contact");

        // Change plugin to user id
        sdf::ElementPtr plugin = model->FindElement("plugin");
        plugin->GetAttribute("filename")->SetFromString(pluginPath);
        plugin->FindElement("ID")->Set(std::to_string(user->ID));
        plugin->FindElement("Hand")->Set(hand);

        // plugin->FindElement("maxForce")->Set("3.0");

        return sdf.ToString();
    };

    std::string createBodySDF(UserConfigPtr user){
        // sdf::ElementPtr actorPtr = std::make_shared<sdf::Element>();
        sdf::SDF sdf;
        std::string full_name = "body_" + std::to_string(user->ID);
        std::string dir = m_fileServer->findDirectory("body_collision") / "model.sdf";
        std::string fileContent = m_fileServer->read(dir);
        sdf.SetFromString(fileContent);     

        // std::cout << "Creating " << full_name << " Model" << std::endl;
        sdf::ElementPtr model = sdf.Root()->FindElement("model");
        model->GetAttribute("name")->SetFromString(full_name);

        sdf::ElementPtr plugin = model->FindElement("plugin");
        std::string pluginPath = m_fileServer->findFile("libGazeboClassicBodyPlugin.so");
        plugin->GetAttribute("filename")->SetFromString(pluginPath);
        plugin->FindElement("ID")->Set(std::to_string(user->ID));

        sdf::ElementPtr sdfLink = model->GetFirstElement();

        for (int i = 0 ; i < 6 ; i++) {
            sdfLink = sdfLink->GetNextElement();
            sdf::ElementPtr contact = sdfLink->FindElement("sensor")->FindElement("contact")->FindElement("topic");
            contact->Set("~/"+full_name+"/contact");
            // std::cout << sdfLink->GetAttribute("filename") << std::endl;
        }
        return sdf.ToString();
    };

    void loadWorldPlugin(std::string name, std::string filename) {
        sdf::SDF sdf;
        std::string _filename = m_fileServer->findFile("libGazeboClassicPayloadPlugin.so");
                // <visual name ='visual'>\
                //     <geometry>\
                //     <sphere><radius>0.5</radius></sphere>\
                //     </geometry>\
                // </visual>\
        
        sdf.SetFromString(
        "<sdf version ='1.4'>\
            <model name ='payload'>\
                <plugin name= 'payload_plugin' filename= '"+_filename+"'>\
                    <pname>"+name+"</pname>\
                    <pfilename>"+filename+"</pfilename>\
                </plugin>\
                <pose>1 0 0 0 0 0</pose>\
                <link name ='link'>\
                </link>\
            </model>\
            </sdf>");
        gazebo::msgs::Factory payloadMsg;
        payloadMsg.set_sdf(sdf.ToString());
        this->factoryPub->Publish(payloadMsg);

    }
};
}
