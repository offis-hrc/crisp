#include <gazebo/physics/Model.hh>
#include <gazebo/physics/World.hh>
#include <sdf/sdf.hh>
#include <gazebo/transport/Node.hh>

#include "PayloadPlugin.hpp"


using namespace gazebo;
GZ_REGISTER_MODEL_PLUGIN(PayloadPlugin)

/////////////////////////////////////////////////
void PayloadPlugin::Load(physics::ModelPtr _model, sdf::ElementPtr _sdf)
{
    this->model = _model;
    this->world = _model->GetWorld();

    // std::cout << "--" << std::endl;
    std::string fullpath = "";
    if (_sdf->HasElement("pfilename")){
        fullpath = _sdf->Get<std::string>("pfilename");
    }
    if (fullpath.empty()) {
        std::cout << "No filename provided" << std::endl;
        this->_delete_self();
    }

    std::size_t pos = fullpath.find_last_of("/\\");
    if (pos == std::string::npos) {
        std::cout << "cant split fullpath: " << fullpath << std::endl;
        return;
    }

    std::string directory = fullpath.substr(1, pos) + "/";
    std::string filename = fullpath.substr(pos + 1);

    std::string name = filename;
    if (_sdf->HasElement("pname")){
        name = _sdf->Get<std::string>("pname");
    }


    sdf::SDF plugin_sdf;
    if (_sdf->HasElement("psdf")){
        std::string sdf_string = _sdf->Get<std::string>("psdf");
        plugin_sdf.SetFromString(sdf_string);   
    }




    auto sysPaths = common::SystemPaths::Instance();
    sysPaths->AddPluginPaths(directory);
    
    // TODO check if this plugin already exists 
    this->world->LoadPlugin(
        filename,
        name,
        plugin_sdf.Root()
    );

    std::cout << "PAYLOAD PLUGIN:" << "\n\tName: " << name << "\n\tFilename: " << filename << "\n\tDirectory: " << directory << std::endl; 

    this->_delete_self();

}

void PayloadPlugin::_delete_self(){
    // this->world->RemoveModel(this->model);

    transport::NodePtr node = transport::NodePtr(new transport::Node());
    node->Init();

    transport::PublisherPtr request_pub = node->Advertise<msgs::Request>("~/request");
    msgs::Request *msg = msgs::CreateRequest("entity_delete", this->model->GetName());
    request_pub->Publish(*msg);
    delete msg;
}