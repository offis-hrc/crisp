#pragma once

#define NOMINMAX

#include <memory>
#include <fstream>
#include <vector>
#include <chrono>
#include <thread>
#include <mutex>
#include <limits>
#include <google/protobuf/message.h>
#include <google/protobuf/io/zero_copy_stream_impl.h>
#include <google/protobuf/util/delimited_message_util.h>

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"
#include "Crisp/Common/Time.hpp"
#include "Crisp/Backbone/Backbone.hpp"
#include "Router.pb.h"
#include "Time.pb.h"



namespace Backbone {

class Recorder : public BaseBackbone {
public:
    Recorder(std::shared_ptr<FileServer> fileServer , std::shared_ptr<WebSocketWrapper> socket) : BaseBackbone(fileServer, socket) {};
    
    std::string getName() {return "Recorder";}

    void setFile(fs::path file) {this->file = file;}
    
    enum Mode {
        REPLAY,         //=0
        RECORD_ENGINE,  //=1
        RECORD_CLIENT,  //=2
        RECORD_BOTH,    //=3
    };
    
    static void dumpInfo(fs::path path) {
        std::ifstream input;
        input.open(path, std::ios::in | std::ios::binary);
        std::unique_ptr<google::protobuf::io::IstreamInputStream> input_stream = std::make_unique<google::protobuf::io::IstreamInputStream>(&input);

        bool done = false;
        bool clean_eof;

        // INFOS
        // Length in seconds
        // number messages

        size_t count = 0;
        
        bool has_start_time = false;
        uint64_t start_time = 0;
        uint64_t end_time = 0;

        while(!done){
            auto msg = std::make_shared<Router>();
            bool ok = google::protobuf::util::ParseDelimitedFromZeroCopyStream(
                msg.get(), input_stream.get(), &clean_eof
            );
            if (!ok && !clean_eof) {
                std::cout << "[ERROR] Failed to parse message. clean_eof: " << clean_eof << std::endl;
                std::cout << "[INFO] Stream state - EOF: " << input.eof()
                << ", Fail: " << input.fail()
                << ", Bad: " << input.bad()
                << ", Position: " << input.tellg()
                << std::endl;
                break;
            }
            if (clean_eof) {
                break;
            }

            if (!has_start_time){
                has_start_time = true;
                start_time = msg->timestamp();
            }
            else {
                end_time = msg->timestamp();
            }
            count++;
            // std::cout << msg->endpoint() << std::endl;
        }
        std::cout << "== ["<<path.filename()<<"] =="<< std::endl;
        std::cout << "\t Message count: " << count << std::endl;
        double elapsed = ((double)end_time - (double)start_time)*1e-6;
        std::cout << "\t Recording length: " << elapsed << " s" << std::endl;
    }

    void setMode(Mode mode){this->mode = mode;}

    bool isConnected() override {return true;}

    void initilize() override {
        // Load File here
        std::cout << "Sarting Recording with filename " << this->file << "\nand mode " << this->mode << std::endl;
        // REPLACE
        // m_manager->engineConnectedEvent().connect(std::bind(&Recorder::onEngineConnect, this));
        // m_manager->engineDisconnectedEvent().connect(std::bind(&Recorder::onEngineDisconnect, this));

    }

    void start() override {
        if (mode == Mode::REPLAY) {
            // REPLACE
            // engineID = m_manager->getPhysicsEngine()->getID();
            std::cout << "Engine ID: " << engineID << std::endl;;
            m_input.open(this->file, std::ios::in | std::ios::binary);
            m_input_stream = std::make_unique<google::protobuf::io::IstreamInputStream>(&m_input);
            // this->replayThread = std::thread(&Recorder::replayWorker, this);
        } else {
            m_output.open(this->file, std::ios::out | std::ios::binary | std::ios::trunc);
        }

        if (mode == Mode::RECORD_ENGINE || mode == Mode::RECORD_BOTH){
            std::cout << "[Recorder] Recoding Engine messages "<< std::endl;
            InternalModifieCallback cb = [&] (const std::string& endpoint, MsgPtr msg) {
                try {
                    if (!msg) {return;}
                    // std::cout << "Recoding internal message:: " << endpoint << std::endl;
    
                    writeLock.lock();
                    RouterMessagePtr outMsg = std::make_shared<Router>();
                    std::string data;
                    msg->SerializeToString(&data);
                    outMsg->set_data(data);
                    outMsg->set_endpoint(endpoint);
                    outMsg->set_clientid(-1);
                    
                    uint64_t elapsed = lastSimTime - startSimTime;
                    if (elapsed == std::numeric_limits<uint64_t>::max()){
                        elapsed = 0;
                    }
                    outMsg->set_timestamp(elapsed);

                    // auto now = std::chrono::steady_clock::now();
                    // auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_start_time).count();
                    // outMsg->set_timestamp(static_cast<uint64_t>(elapsed));

                    bool res = google::protobuf::util::SerializeDelimitedToOstream(*outMsg, &m_output);
                    m_output.flush();
                    writeLock.unlock();
    
                }
                catch (...) {
                    return ;
                }
            };
            // REPLACE
            // m_manager->connectInternalPhysics(this->getID(),"Scene/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Pose/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"PoseArray/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Hand/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Hand/Right/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Hand/Left/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Skeleton/Get",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Collision/Update",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Collision/Started",cb);
            // m_manager->connectInternalPhysics(this->getID(),"Collision/Ended",cb);
            // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Update",cb);
            // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Started",cb);
            // m_manager->connectInternalPhysics(this->getID(),"CollisionAvg/Ended",cb);
        }

        InternalModifieCallback timeCb = [&] (const std::string& endpoint, MsgPtr msg) {
            std::shared_ptr<Time> timeMsg = std::static_pointer_cast<Time>(msg);
            this->lastSimTime = timeMsg->time();
            if (this->startSimTime == 0) {
                this->startSimTime = this->lastSimTime;
            }
            std::cout << "elapsed " << (lastSimTime - startSimTime) << std::endl;
        };

        // std::cout << "Connecting " << std::endl;
        // REPLACE
        // m_manager->connectInternalPhysics(this->getID(),"Time", timeCb);

        m_start_time = std::chrono::steady_clock::now();
        if (mode == Mode::REPLAY) {
            std::cout << "[Recorder] start replay" << std::endl;
            stopReplay = false;
            this->replayThread = std::thread(&Recorder::replayWorker, this);
        }

    }

    void deinitilize() override {
        std::cout << "[Recorder] closing" << std::endl;
        if (m_input.is_open()) {
            m_input.close();
            stopReplay = true;
            this->replayThread.join();
        }
        if (m_output.is_open()) {
            m_output.flush();
            m_output.close();
            std::cout << "[Recorder] Flushed and closed" << std::endl;
        }
    }

    void receive_VR_Enter(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("VR/Enter", msg);
    }
    void receive_VR_Exit(UserConfigPtr user, std::shared_ptr<Request> msg) override {
        this->_route("VR/Exit", msg);
    }
    void receive_Pose_Set(UserConfigPtr user, std::shared_ptr<Pose> msg) override {
        this->_route("Pose/Set", msg);
    }
    void receive_PoseArray_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("PoseArray/Set", msg);
    }
    void receive_Skeleton_Set(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg) override {
        this->_route("Skeleton/Set", msg);
    }
    void receive_Factory_Create(UserConfigPtr user, std::shared_ptr<ModelMsg> msg) override {
        this->_route("Factory/Create", msg);
    }
    void receive_Hand_Set(UserConfigPtr user, std::shared_ptr<HandState> msg) override {
        this->_route("Hand/Set", msg);
    }
    void receive_Body_Set(UserConfigPtr user, std::shared_ptr<PoseArray> msg) override {
        this->_route("Body/Set", msg);
    }
    
    void receive_Time(UserConfigPtr user, std::shared_ptr<Time> msg)  override {
        this->_route("Time", msg);
    }
    void receive_Scene_Get(UserConfigPtr user, std::shared_ptr<Scene> msg)  override {
        this->_route("Scene/Get", msg);
    }
    void receive_Pose_Get(UserConfigPtr user, std::shared_ptr<Pose> msg)  override {
        this->_route("Pose/Get", msg);
    }
    void receive_PoseArray_Get(UserConfigPtr user, std::shared_ptr<PoseArray> msg)  override {
        this->_route("PoseArray/Get", msg);
    }
    void receive_Hand_Get(UserConfigPtr user, std::shared_ptr<HandStateArray> msg)  override {
        this->_route("Hand/Get", msg);
    }
    void receive_Hand_Left_Get(UserConfigPtr user, std::shared_ptr<HandState> msg)  override {
        this->_route("Hand/Left/Get", msg);
    }
    void receive_Hand_Right_Get(UserConfigPtr user, std::shared_ptr<HandState> msg)  override {
        this->_route("Hand/Right/Get", msg);
    }
    void receive_Skeleton_Get(UserConfigPtr user, std::shared_ptr<SkeletonPose> msg)  override {
        this->_route("Skeleton/Get", msg);
    }
    void receive_Collision_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/Started", msg);
    }
    void receive_Collision_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/Update", msg);
    }
    void receive_Collision_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("Collision/End", msg);
    }
    void receive_CollisionAvg_Started(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/Started", msg);
    }
    void receive_CollisionAvg_Update(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/Update", msg);
    }
    void receive_CollisionAvg_End(UserConfigPtr user, std::shared_ptr<CollisionArray> msg)  override {
        this->_route("CollisionAvg/End", msg);
    }


private:
    
    inline void _route(std::string endpoint, MsgPtr msg) {

        if (this->mode < Mode::RECORD_CLIENT){
            // std::cout << "Not recording client msg" << std::endl;
            return;
        }
        

        // 

        writeLock.lock();
        RouterMessagePtr outMsg = std::make_shared<Router>();
        std::string data;
        msg->SerializeToString(&data);
        outMsg->set_data(data);
        outMsg->set_endpoint(endpoint);

        // TODO use lastTime uint64_t instead of now if it was set
        if (!engineRunning){
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - m_start_time).count();
            
            if (elapsed <= 0) {
                std::cout << "Error with timestamp :\n\t" << elapsed << "\n\t" << outMsg->timestamp() << std::endl;
                elapsed = 0;
            }
            outMsg->set_timestamp(static_cast<uint64_t>(elapsed));
        }
        else {
            uint64_t elapsed = lastSimTime - startSimTime;
            if (elapsed == std::numeric_limits<uint64_t>::max()){
                elapsed = 0;
            }
            outMsg->set_timestamp(elapsed);
        }
        

        bool res = google::protobuf::util::SerializeDelimitedToOstream(*outMsg, &m_output);
        m_output.flush();
        writeLock.unlock();
    }

    void receive_Engine_Open_Connection() override {
        info("Engine connected reset replay");
        engineRunning = true;

        // reset
        stopReplay = true;
        if (replayThread.joinable()) {
            replayThread.join();
        }
        else {
            error("Replay not joinable");
        }
        m_input_stream.release();
        m_input.close();
        m_input.open(this->file, std::ios::in | std::ios::binary);
        m_input_stream = std::make_unique<google::protobuf::io::IstreamInputStream>(&m_input);
        stopReplay = false;
        this->replayThread = std::thread(&Recorder::replayWorker, this);
    }

    void receive_Engine_Close_Connection() override {
        std::cout << "[Recorder] an engine disconnected" << std::endl;
        engineRunning = false;
    }

    void replayWorker(){
        // std::cout << "In thread" << std::endl;

        bool SKIP_TO_VR_ENTER = true;

        bool clean_eof = false;
        m_start_time = std::chrono::steady_clock::now();
        
        replayRunning = true;
        std::cout << "Relay worker started with " << stopReplay << std::endl;
        while (!stopReplay) {

            auto msg = std::make_shared<Router>();
            bool ok = google::protobuf::util::ParseDelimitedFromZeroCopyStream(
                msg.get(), m_input_stream.get(), &clean_eof
            );

            // if (msg->endpoint() == "Collision/Started") {
            //     std::cout << "Message on Collision" << std::endl;
            // }
            // std::cout << "Msg on " << msg->endpoint() << std::endl; 

            // std::cout << "[" << msg->clientid() << "] "<< msg->endpoint() << std::endl;
            if (!ok && !clean_eof) {
                std::cout << "[ERROR] Failed to parse message. clean_eof: " << clean_eof << std::endl;
                std::cout << "[INFO] Stream state - EOF: " << m_input.eof()
                          << ", Fail: " << m_input.fail()
                          << ", Bad: " << m_input.bad()
                          << ", Position: " << m_input.tellg()
                          << std::endl;
                break;
            }

            if (clean_eof) {
                std::cout << "Recording Ended" << std::endl;
                break;
            }

            if (SKIP_TO_VR_ENTER){
                if (msg->endpoint() == "VR/Enter"){
                    std::cout << "First VR Enter" << std::endl;
                    // startSimTime = lastSimTime;
                    vrEnterOffset = msg->timestamp();
                    Timer::reset();
                    SKIP_TO_VR_ENTER = false;
                }
            }

            uint64_t elapsed = Timer::dtime();
            uint64_t msg_timestamp = msg->timestamp();
            uint64_t delay = msg_timestamp - elapsed - vrEnterOffset;

            // std::cout << "\t" << msg_timestamp << " => " << msg->endpoint() << std::endl;;
            if (delay == std::numeric_limits<uint64_t>::max()){
                delay = 0;
            }

            if (!SKIP_TO_VR_ENTER){
                std::this_thread::sleep_for(std::chrono::microseconds(delay));
            }

            if (stopReplay) {break;}

            int id = msg->clientid();

            // clientid -1 signifies that the message was saved as engine -> client
            // when a physics engine is running we dont want to send double the messages
            // from the recording
            if (id == -1 && !engineRunning){
                std::cout << "send from engine but it is running" << std::endl;
                // id = 0;
                // if (genericMsg) this->m_socket->send(this->getID(),nullptr, genericMsg, msg->endpoint());
            }
            else {
                if (msg->endpoint() == "Config") {
                    return;
                }
                MsgPtr genericMsg = this->convertToMsg(msg);
                UserConfigPtr user;
                if (id >= mockUserArray.size()) {
                    mockUserArray.resize(id+1);
                    user = std::make_shared<UserConfig>(
                        id,
                        nullptr
                    );
                    mockUserArray[id] = user;
                }
                else {
                    user = mockUserArray[id];
                }
                
                
                // REPLACE
                m_socket->internal_routing(this->getID(),user,genericMsg,msg->endpoint());
            }
        }
    
        info("Replay Ended");
        replayRunning = false;
    }

    MsgPtr convertToMsg(RouterMessagePtr protobufMsg){
        std::string endpoint = protobufMsg->endpoint();

        if (endpoint == "Scene/Get") {
            std::shared_ptr<Scene> msg = std::make_shared<Scene>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Pose/Get") {
            std::shared_ptr<Pose> msg = std::make_shared<Pose>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }       
        }
        else if (endpoint == "PoseArray/Get") {
            std::shared_ptr<PoseArray> msg = std::make_shared<PoseArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }

        else if (endpoint == "Collision/Update") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "Collision/Started") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "Collision/End") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "CollisionAvg/Update") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "CollisionAvg/Started") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "CollisionAvg/End") {
            std::shared_ptr<CollisionArray> msg = std::make_shared<CollisionArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "Hand/Get") {
            std::shared_ptr<HandStateArray> msg = std::make_shared<HandStateArray>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }

        }
        else if (endpoint == "Hand/Left/Get") {
            std::shared_ptr<HandState> msg = std::make_shared<HandState>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Hand/Right/Get") {
            std::shared_ptr<HandState> msg = std::make_shared<HandState>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Skeleton/Get") {
            std::shared_ptr<SkeletonPose> msg = std::make_shared<SkeletonPose>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Info") {
            std::shared_ptr<Response> msg = std::make_shared<Response>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Time") {
            std::shared_ptr<Time> msg = std::make_shared<Time>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Hand/Set") {
            std::shared_ptr<HandState> msg = std::make_shared<HandState>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "Skeleton/Set") {
            std::shared_ptr<SkeletonPose> msg = std::make_shared<SkeletonPose>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "VR/Enter") {
            std::shared_ptr<Request> msg = std::make_shared<Request>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else if (endpoint == "VR/Exit") {
            std::shared_ptr<Request> msg = std::make_shared<Request>();
            if (msg->ParseFromString(protobufMsg->data())){
                return msg;
            }
        }
        else {
            std::cout << "[Recorder]" << endpoint << " cant be turned to MsgPtr" << std::endl;
            return nullptr;
        }
        return nullptr;
    }
    

    uint64_t vrEnterOffset = 0;

    uint64_t startSimTime = 0;
    uint64_t lastSimTime = 0;

    bool engineRunning;
    int engineID;

    std::thread replayThread;
    std::mutex writeLock;

    fs::path file;
    Mode mode;

    std::vector<UserConfigPtr> mockUserArray;

    std::ofstream m_output;
    std::ifstream m_input;
    std::atomic_bool stopReplay = false;
    std::atomic_bool replayRunning = false;
    std::unordered_map<uint32_t, UserConfigPtr> m_mockUsers;

    std::unique_ptr<google::protobuf::io::IstreamInputStream> m_input_stream;

    std::chrono::steady_clock::time_point m_start_time;

};
}