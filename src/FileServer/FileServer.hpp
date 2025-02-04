#ifndef VRSIM_FILE_MANAGER_HH
#define VRSIM_FILE_MANAGER_HH
// ----------------------------------------------
//                  File Server
// The Fileserver handels all relevant local files,
// it is resonsible for finding local files like plugins, models, etc
// and can also send them to a client over File msgs
// ----------------------------------------------

#include "File.pb.h"

#include <filesystem>
#include <thread>
#include <atomic>
#include <chrono>
#include <fstream>
#include <stdlib.h>
#include <iostream>
#include <cmath>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>

#include "Websocket/UserConfig.hpp"
#include "Websocket/WebSocketWrapper.hpp"


using namespace vrsim::msgs;
namespace fs = std::filesystem;


class FileServer {
public:
    FileServer(std::shared_ptr<WebSocketWrapper> socket) : socket_(socket){
        this->root = fs::current_path();
        const fs::path vrsim_root_path =  fs::canonical("/proc/self/exe"); //std::getenv("VRSIM_EXECUTABLE_PATH");
        if (!vrsim_root_path.empty()) {
            this->root = vrsim_root_path.parent_path();
        } 

        std::cout << "Executable root path " << this->root << std::endl;
        socket_->enpointEvents["Request"].connect(FileServer::createMessageSerializer<Request>(
            &FileServer::requestMsgCallback, this
        ));
        
    }

    template<typename MessageType, typename ClassType>
    static EventCallback createMessageSerializer(void (ClassType::*method)(UserConfigPtr, std::shared_ptr<MessageType>), ClassType* instance) {
        return [method, instance](UserConfigPtr user, std::shared_ptr<vrsim::msgs::Router> msg) {
            std::shared_ptr<MessageType> data = std::make_shared<MessageType>();
            if (data->ParseFromString(msg->data())) {
                (instance->*method)(user, data);
            } else {
                std::cerr << "Failed to parse message data into the specified type." << std::endl;
            }
        };
    }

    void addPath(std::string path) {
        std::stringstream tmp(path);
        std::vector<std::string> paths;
        std::string segment;
        while(std::getline(tmp, segment, ':'))
        {
            paths.push_back(segment);
        }
        for (auto _path : paths) {
            if (_path.empty() || !this->exists(_path)){
                std::cout << _path << " does not exist" << std::endl;
                return;
            }

            int cnt = std::count(searchPaths.begin(), searchPaths.end(), _path); 
            if (cnt >= 1) {return;}

            searchPaths.push_back(_path);
        }
    }

    void addRelativePath(std::string path) {
        std::stringstream tmp(path);
        std::vector<std::string> paths;
        std::string segment;
        while(std::getline(tmp, segment, ':'))
        {
            paths.push_back(segment);
        }
        for (auto _path : paths) {
            fs::path full_path = this->root / _path;
            if (full_path.empty() || !this->exists(full_path)){
                std::cout << full_path << " does not exist" << std::endl;
                return;
            }

            int cnt = std::count(searchPaths.begin(), searchPaths.end(), full_path); 
            if (cnt >= 1) {return;}

            searchPaths.push_back(_path);
        }
    }

    fs::path findFile(const std::string& filename) {
        for (const auto& entry : fs::recursive_directory_iterator(this->root)) {
            if (fs::is_regular_file(entry) && 
                    (entry.path().filename() == filename || entry.path().filename().string() == filename)
                ) {
                return entry.path();
            }
        }
        for (const auto& path : searchPaths) {
            for (const auto& entry : fs::recursive_directory_iterator(path)) {
                if (fs::is_regular_file(entry) && 
                        (entry.path().filename() == filename || entry.path().filename().string() == filename)
                    ) {
                    return entry.path();
                }
            }
        }
        return ""; // Return an empty path if file not found
    }

    bool exists(const char* path){
        fs::path fspath = path;
        return fs::is_directory(fspath) || fs::exists(fspath);
    }

    bool exists(const std::string& path){
        fs::path fspath = path;
        return fs::is_directory(fspath) || fs::exists(fspath);
    }

    bool exists(fs::path path){
        return fs::is_directory(path) || fs::exists(path);
    }

    fs::path findDirectory(const std::string& dirname) {
        for (const auto& entry : fs::recursive_directory_iterator(this->root)) {
            if (fs::is_directory(entry) && entry.path().filename() == dirname) {
                return entry.path();
            }
        }
        for (const auto& path : this->searchPaths) {
            for (const auto& entry : fs::recursive_directory_iterator(path)) {
                if (fs::is_directory(entry) && entry.path().filename() == dirname) {
                    return entry.path();
                }
            }
        }
        return ""; // Return an empty path if directory not found
    }

    fs::path findDirectory(const fs::path base_dir, const std::string& dirname) {
        for (const auto& entry : fs::recursive_directory_iterator(base_dir)) {
            if (fs::is_directory(entry) && entry.path().filename() == dirname) {
                return entry.path();
            }
        }       
        
        for (const auto& entry : fs::recursive_directory_iterator(this->root)) {
            if (fs::is_directory(entry) && entry.path().filename() == dirname) {
                return entry.path();
            }
        }
        for (const auto& path : this->searchPaths) {
            for (const auto& entry : fs::recursive_directory_iterator(path)) {
                if (fs::is_directory(entry) && entry.path().filename() == dirname) {
                    return entry.path();
                }
            }
        }
        return ""; // Return an empty path if directory not found
    }

    std::string read(const fs::path path) {
        std::string content;
        if (!this->exists(path)) {return content;}

        std::ifstream fileStream(path, std::ios::in | std::ios::binary);

        if (fileStream) {
            fileStream.seekg(0, std::ios::end);
            content.resize(fileStream.tellg());
            fileStream.seekg(0, std::ios::beg);
            fileStream.read(&content[0], content.size());
        }

        return content;        
    }

private:
    void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg){
        if (msg->type() == "File"){
            std::cout << msg->DebugString() << std::endl;
            if (this->threadRunning == false){
                if (this->sendThread.joinable()) {
                    this->sendThread.join();
                }
                this->threadRunning = true;
                const std::string filePath = msg->ask();
                this->sendThread = std::thread(&FileServer::sendFile, this, user, filePath);
            }
            else {
                std::cout << "File sending process already happening";
                // TODO mutex and append to queue
            }
        }

    }
 
    // untested and unused
    void sendFile(UserConfigPtr user, const std::string path){
        
        // chunk size of 0.1 MB 
        long long chunkSize = static_cast<long long>(0.2 * 1024 * 1024);

        std::ifstream fileStream;
        fileStream.open(path, std::ios::binary);
        if (!fileStream.is_open()) {
            File fileMsg;
            fileMsg.set_name("404");
            RouterMessagePtr outMsg = std::make_shared<Router>();
            std::string data;
            fileMsg.SerializeToString(&data);
            outMsg->set_data(data);
            outMsg->set_endpoint("File/Get");
            socket_->send(outMsg);
            this->threadRunning = false;
            return;
        }

        long long fileSize = fs::file_size(path);
        unsigned int fragment_count = 0;
        int total_fragment_count = static_cast<int>(std::ceil(fileSize/chunkSize));
        std::cout << "Sending File " << path << "(Size "<< (fileSize/1024.0/1024.0) << " MB) over " << total_fragment_count << " fragments" << std::endl;


        // TODO why are more chunks send than needed ?
        for (long long i = 0; i < fileSize; i += chunkSize) {
            long long remainingBytes = fileSize - i;
            long long bytesToRead = std::min<long long>(chunkSize, remainingBytes);

            std::vector<char> buffer(bytesToRead);
            fileStream.read(buffer.data(), bytesToRead);
            std::string byteString(buffer.begin(), buffer.end());

            File fileMsg;
            fileMsg.set_name(path);
            fileMsg.set_total_fragments(total_fragment_count);
            fileMsg.set_current_fragment(fragment_count);
            fileMsg.set_chunk_size(bytesToRead);
            fileMsg.set_chunk(byteString);

            RouterMessagePtr outMsg = std::make_shared<Router>();
            std::string data;
            fileMsg.SerializeToString(&data);
            outMsg->set_data(data);
            outMsg->set_endpoint("File/Get");
            socket_->send(outMsg);
            fragment_count++;
        }
        // TODO mutex and check queue length
        // if something in queue, recursivly call this method
        // _sending = true;
        this->threadRunning = false;
        return;
    }

    void receiveFileCallback(UserConfigPtr user, std::shared_ptr<File> msg){

    }

    int max_concurrent_send_operations = 1;
    int current_send_operations = 0;
    std::vector<std::pair<UserConfigPtr,std::string>> sendQueue; 
    // std::vector<std::thread> threadPool;
    std::thread sendThread;
    std::atomic_bool threadRunning = false;


    std::shared_ptr<WebSocketWrapper> socket_;
    fs::path root;
    std::vector<fs::path> searchPaths;

};


#endif