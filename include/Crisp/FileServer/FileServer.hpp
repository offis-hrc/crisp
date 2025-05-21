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

#include "Crisp/Websocket/UserConfig.hpp"
#include "Crisp/Websocket/WebSocketWrapper.hpp"


using namespace vrsim::msgs;
namespace fs = std::filesystem;


class FileServer {
public:
    /**
     * @brief Constructs a FileServer instance.
     * 
     * @param socket A shared pointer to the WebSocketWrapper used to interact with the network.
     */
    FileServer(std::shared_ptr<WebSocketWrapper> socket);

    /**
     * @brief Adds a new path to the internal list of search directories.
     * 
     * The FileServer will look in these directories when trying to resolve file or directory names.
     * 
     * @param paths A path string (relative or absolute) to add to the search list.
     */
    void addPath(std::string paths);

    /**
     * @brief Attempts to create a valid file path in a known directory.
     * 
     * This method returns a path to a writable location within the known search directories
     * where a file with the given name could be created.
     * 
     * @param filename Name of the file to resolve.
     * @return fs::path A valid file path if a directory is writable, or an empty path if not found.
     */
    fs::path tryCreatePath(const std::string& filename);

    /**
     * @brief Searches for a file in the known search directories.
     * 
     * @param filename The name of the file to locate.
     * @return fs::path Full path to the file if found, or an empty path if not found.
     */
    fs::path findFile(const std::string& filename);

    /**
     * @brief Checks if a file exists at the given C-style path.
     * 
     * @param path The file path as a C-string.
     * @return true if the file exists, false otherwise.
     */
    bool exists(const char* path);

    /**
     * @brief Checks if a file exists at the given string path.
     * 
     * @param path The file path as a std::string.
     * @return true if the file exists, false otherwise.
     */
    bool exists(const std::string& path);

    /**
     * @brief Checks if a file exists at the given filesystem path.
     * 
     * @param path The file path as a fs::path.
     * @return true if the file exists, false otherwise.
     */
    bool exists(fs::path path);

    /**
     * @brief Searches for a directory with the given name in the known search paths.
     * 
     * @param dirname Name of the directory to locate.
     * @return fs::path Full path to the directory if found, or an empty path if not found.
     */
    fs::path findDirectory(const std::string& dirname);

    /**
     * @brief Searches for a directory starting from a base directory.
     * 
     * @param base_dir The base directory to begin the search.
     * @param dirname The name of the directory to find within the base.
     * @return fs::path Full path if the directory is found, or an empty path otherwise.
     */
    fs::path findDirectory(const fs::path base_dir, const std::string& dirname);

    /**
     * @brief Reads the contents of a file at the given path into a string.
     * 
     * @param path Filesystem path of the file to read.
     * @return std::string The contents of the file.
     */
    std::string read(const fs::path path);

private:
    void requestMsgCallback(UserConfigPtr user, std::shared_ptr<Request> msg);
    
    // untested and unused
    void sendFile(UserConfigPtr user, const std::string path);

    void receiveFileCallback(UserConfigPtr user, std::shared_ptr<File> msg){}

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