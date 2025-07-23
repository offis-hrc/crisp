#pragma once
#include "Pose.pb.h"
#include "Scene.pb.h"
#include <ignition/msgs.hh>

#include <unordered_map>

struct NamesDB {
    void add(const int id, std::string name){
        names[id] = name;
    }
    bool has(const int id){
        return names.find(id) != names.end();
    }

    std::string get(const int id, std::string def = ""){
        auto it = names.find(id);
        if (it == names.end()){return def;}
        return it->second;
    }

private:
    std::unordered_map<int,std::string> names;
} namesDB;

void convert(vrsim::msgs::quaternion *out, const gz::msgs::Quaternion &in);
void convert(vrsim::msgs::vector3 *out, const gz::msgs::Vector3d &in);
void convert(vrsim::msgs::Pose *out, const gz::msgs::Pose &in);
void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Model &in);
void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Link &in);
void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Visual &in);
void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Collision &in);
void convert(vrsim::msgs::Light *out, const gz::msgs::Light &in);

inline void convert(vrsim::msgs::vector3 *out, const gz::msgs::Vector3d &in) {
    out->set_x(in.x());out->set_y(in.y());out->set_z(in.z());
}

inline void convert(vrsim::msgs::quaternion *out, const gz::msgs::Quaternion &in){
    out->set_x(in.x());out->set_y(in.y());out->set_z(in.z());out->set_w(in.w());
}

inline void convert(vrsim::msgs::Pose *out, const gz::msgs::Pose &in){
    out->set_name(namesDB.get(in.id(),in.name()));
    convert(out->mutable_position(),in.position());
    convert(out->mutable_orientation(),in.orientation());
}

inline void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Model &in){
    
    // out->set_name(in.name());
    
    convert(out->mutable_position(),in.pose().position());
    convert(out->mutable_orientation(),in.pose().orientation());

    out->set_is_static(in.is_static());

    if (in.has_scale()) {
        out->mutable_scale()->set_x(in.scale().x());
        out->mutable_scale()->set_y(in.scale().y());
        out->mutable_scale()->set_z(in.scale().z());              
    }

    // Recursively convert nested models
    for (const auto& gModel : in.model()) {
        auto model = out->add_models();
        model->set_name(out->name() + "::" + gModel.name());
        namesDB.add(gModel.id(), model->name());
        convert(model,gModel);
    }

    for (const auto& gLink : in.link()) {
        // std::cout << "-------------" << std::endl;
        // std::cout << gLink.DebugString() << std::endl;
        auto link = out->add_models();
        namesDB.add(gLink.id(), link->name());
        link->set_name(out->name() + "::" + gLink.name());
        convert(link,gLink);
    }

}

inline void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Link &in) {

    // out->set_name(in.name());
    convert(out->mutable_position(),in.pose().position());
    convert(out->mutable_orientation(),in.pose().orientation());

    // Determine the type of geometry and set accordingly
    for (const auto& gVisual : in.visual()) {
        auto visual = out->add_models();
        visual->set_name(out->name() + "::"+ gVisual.name());
        namesDB.add(gVisual.id(), visual->name());
        convert(visual, gVisual);

    } 
    for (const auto& gCollision : in.collision()) {
        auto collision = out->add_models();
        collision->set_name(out->name() + "::"+ gCollision.name());
        namesDB.add(gCollision.id(), collision->name());
        convert(collision, gCollision);

    }
}

inline void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Visual &in){

    if (!in.has_geometry()) {
        return;
    }
    
    // out->set_name(in.name());

    switch (in.geometry().type()) {
        case gz::msgs::Geometry::BOX:
            out->mutable_box()->mutable_size()->set_x(in.geometry().box().size().x());
            out->mutable_box()->mutable_size()->set_y(in.geometry().box().size().z());
            out->mutable_box()->mutable_size()->set_z(in.geometry().box().size().y());
            break;
        case gz::msgs::Geometry::CYLINDER:
            out->mutable_cylinder()->set_radius(in.geometry().cylinder().radius());
            out->mutable_cylinder()->set_length(in.geometry().cylinder().length());
            break;
        case gz::msgs::Geometry::SPHERE:
            out->mutable_sphere()->set_radius(in.geometry().sphere().radius());
            break;
        case gz::msgs::Geometry::PLANE:
            out->mutable_plane()->mutable_normal()->set_x(in.geometry().plane().normal().x());
            out->mutable_plane()->mutable_normal()->set_y(in.geometry().plane().normal().y());
            out->mutable_plane()->mutable_normal()->set_z(in.geometry().plane().normal().z());

            out->mutable_plane()->mutable_size()->set_x(in.geometry().plane().size().x());
            out->mutable_plane()->mutable_size()->set_y(in.geometry().plane().size().y());
            out->mutable_plane()->set_d(in.geometry().plane().d());
            break;
        case gz::msgs::Geometry::MESH:
            out->mutable_mesh()->set_filename(in.geometry().mesh().filename());
            out->mutable_mesh()->mutable_scale()->set_x(in.geometry().mesh().scale().x());
            out->mutable_mesh()->mutable_scale()->set_y(in.geometry().mesh().scale().y());
            out->mutable_mesh()->mutable_scale()->set_z(in.geometry().mesh().scale().z());
            // std::cout <<"\t\t" << in.name() << " --> " << in.geometry().mesh().filename() << std::endl;
            break;
        case gz::msgs::Geometry::ELLIPSOID:
            out->mutable_elipsoid()->set_x(in.geometry().ellipsoid().radii().x());
            out->mutable_elipsoid()->set_y(in.geometry().ellipsoid().radii().y());
            out->mutable_elipsoid()->set_z(in.geometry().ellipsoid().radii().z());
            break;
        default:
            // Handle unsupported geometry types
            out->set_empty(true);
            break;
    }

    // TODO have default material
    if (in.has_material()){

        MaterialMsg material;
        if (in.material().has_ambient()) {
            out->mutable_material()->mutable_ambient()->set_r(in.material().ambient().r());
            out->mutable_material()->mutable_ambient()->set_g(in.material().ambient().g());
            out->mutable_material()->mutable_ambient()->set_b(in.material().ambient().b());
            out->mutable_material()->mutable_ambient()->set_a(in.material().ambient().a());
        }
        if (in.material().has_diffuse()) {
            out->mutable_material()->mutable_diffuse()->set_r(in.material().diffuse().r());
            out->mutable_material()->mutable_diffuse()->set_g(in.material().diffuse().g());
            out->mutable_material()->mutable_diffuse()->set_b(in.material().diffuse().b());
            out->mutable_material()->mutable_diffuse()->set_a(in.material().diffuse().a());
        }
        if (in.material().has_specular()) {
            out->mutable_material()->mutable_specular()->set_r(in.material().specular().r());
            out->mutable_material()->mutable_specular()->set_g(in.material().specular().g());
            out->mutable_material()->mutable_specular()->set_b(in.material().specular().b());
            out->mutable_material()->mutable_specular()->set_a(in.material().specular().a());
        }
        if (in.material().has_emissive()) {
            out->mutable_material()->mutable_emissive()->set_r(in.material().emissive().r());
            out->mutable_material()->mutable_emissive()->set_g(in.material().emissive().g());
            out->mutable_material()->mutable_emissive()->set_b(in.material().emissive().b());
            out->mutable_material()->mutable_emissive()->set_a(in.material().emissive().a());
        }
        out->mutable_material()->set_lighting(true);
    }

}

inline void convert(vrsim::msgs::ModelMsg *out, const gz::msgs::Collision &in) {

    out->set_is_collision(true);
    // out->set_name(in.name());

    if (in.has_pose()){
        // Set position
        out->mutable_position()->set_x(in.pose().position().x());
        out->mutable_position()->set_y(in.pose().position().y());
        out->mutable_position()->set_z(in.pose().position().z());

        // Set orientation
        out->mutable_orientation()->set_x(in.pose().orientation().x());
        out->mutable_orientation()->set_y(in.pose().orientation().y());
        out->mutable_orientation()->set_z(in.pose().orientation().z());
        out->mutable_orientation()->set_w(in.pose().orientation().w());
    }

    switch (in.geometry().type()) {
        case gz::msgs::Geometry::BOX:
            out->mutable_box()->mutable_size()->set_x(in.geometry().box().size().x());
            out->mutable_box()->mutable_size()->set_y(in.geometry().box().size().z());
            out->mutable_box()->mutable_size()->set_z(in.geometry().box().size().y());
            break;
        case gz::msgs::Geometry::CYLINDER:
            out->mutable_cylinder()->set_radius(in.geometry().cylinder().radius());
            out->mutable_cylinder()->set_length(in.geometry().cylinder().length());
            break;
        case gz::msgs::Geometry::SPHERE:
            out->mutable_sphere()->set_radius(in.geometry().sphere().radius());
            break;
        case gz::msgs::Geometry::PLANE:
            out->mutable_plane()->mutable_normal()->set_x(in.geometry().plane().normal().x());
            out->mutable_plane()->mutable_normal()->set_y(in.geometry().plane().normal().y());
            out->mutable_plane()->mutable_normal()->set_z(in.geometry().plane().normal().z());

            out->mutable_plane()->mutable_size()->set_x(in.geometry().plane().size().x());
            out->mutable_plane()->mutable_size()->set_y(in.geometry().plane().size().y());
            out->mutable_plane()->set_d(in.geometry().plane().d());
            break;
        case gz::msgs::Geometry::MESH:;
            out->mutable_mesh()->set_filename(in.geometry().mesh().filename());
            out->mutable_mesh()->mutable_scale()->set_x(in.geometry().mesh().scale().x());
            out->mutable_mesh()->mutable_scale()->set_y(in.geometry().mesh().scale().y());
            out->mutable_mesh()->mutable_scale()->set_z(in.geometry().mesh().scale().z());
            break;
        default:
            // Handle unsupported geometry types
            out->set_empty(true);
            break;
    }
}


// inline void convert(vrsim::msgs::Light *out, const gz::msgs::light &in) {


//     out->set_name(in.name());
    
//     if (in.type() == gz::msgs::Light::LightType::Light_LightType_POINT){
//         out->set_type(Light::LightType::Light_LightType_POINT);
//     }
//     else if (in.type() == gz::msgs::Light::LightType::Light_LightType_SPOT){
//         out->set_type(Light::LightType::Light_LightType_SPOT);
//     }
//     else if (in.type() == gz::msgs::Light::LightType::Light_LightType_DIRECTIONAL){
//         out->set_type(Light::LightType::Light_LightType_DIRECTIONAL);
//     }

//     if (in.has_pose()) {
//         out->mutable_position()->set_x(in.pose().position().x());
//         out->mutable_position()->set_y(in.pose().position().y());
//         out->mutable_position()->set_z(in.pose().position().z());

//         // Set orientation
//         out->mutable_orientation()->set_x(in.pose().orientation().x());
//         out->mutable_orientation()->set_y(in.pose().orientation().y());
//         out->mutable_orientation()->set_z(in.pose().orientation().z());
//         out->mutable_orientation()->set_w(in.pose().orientation().w());
//     }

//     if (in.has_diffuse()) {
//         out->mutable_diffuse()->set_r(in.diffuse().r());
//         out->mutable_diffuse()->set_g(in.diffuse().g());
//         out->mutable_diffuse()->set_b(in.diffuse().b());
//         out->mutable_diffuse()->set_a(in.diffuse().a());
//     }
//     if (in.has_specular()) {
//         out->mutable_specular()->set_r(in.specular().r());
//         out->mutable_specular()->set_g(in.specular().g());
//         out->mutable_specular()->set_b(in.specular().b());
//         out->mutable_specular()->set_a(in.specular().a());
//     }

//     if (in.has_direction()) {
//         out->mutable_direction()->set_x(in.direction().x());
//         out->mutable_direction()->set_y(in.direction().y());
//         out->mutable_direction()->set_z(in.direction().z());
//     }

//     if (in.has_range()){
//         out->set_range(in.range());
//     }

//     if (in.has_cast_shadows()){
//         out->set_cast_shadows(in.cast_shadows());
//     }
// }
