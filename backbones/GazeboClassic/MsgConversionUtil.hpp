#pragma once
#include "Pose.pb.h"
#include <gazebo/msgs/msgs.hh>

gazebo::msgs::Pose ConvertVRSimPoseToGazeboPose(const Pose &VRSimPoseMsg){
    gazebo::msgs::Pose gazeboPoseMsg;
    gazeboPoseMsg.set_name(VRSimPoseMsg.name());
    // Set position
    gazeboPoseMsg.mutable_position()->set_x(VRSimPoseMsg.position().x());
    gazeboPoseMsg.mutable_position()->set_y(VRSimPoseMsg.position().y());
    gazeboPoseMsg.mutable_position()->set_z(VRSimPoseMsg.position().z());

    // Set orientation
    gazeboPoseMsg.mutable_orientation()->set_x(VRSimPoseMsg.orientation().x());
    gazeboPoseMsg.mutable_orientation()->set_y(VRSimPoseMsg.orientation().y());
    gazeboPoseMsg.mutable_orientation()->set_z(VRSimPoseMsg.orientation().z());
    gazeboPoseMsg.mutable_orientation()->set_w(VRSimPoseMsg.orientation().w());
    return gazeboPoseMsg;
}


gazebo::msgs::Pose_V ConvertPoseArrayToGazebo(std::shared_ptr<PoseArray> inMsg) {
    gazebo::msgs::Pose_V outMsg;
    for (auto vrsim_pose : inMsg->poses()){
        gazebo::msgs::Pose gazebo_pose;

        gazebo_pose.set_name(vrsim_pose.name());

        // Set position
        gazebo_pose.mutable_position()->set_x(vrsim_pose.position().x());
        gazebo_pose.mutable_position()->set_y(vrsim_pose.position().y());
        gazebo_pose.mutable_position()->set_z(vrsim_pose.position().z());

        // Set orientation
        gazebo_pose.mutable_orientation()->set_x(vrsim_pose.orientation().x());
        gazebo_pose.mutable_orientation()->set_y(vrsim_pose.orientation().y());
        gazebo_pose.mutable_orientation()->set_z(vrsim_pose.orientation().z());
        gazebo_pose.mutable_orientation()->set_w(vrsim_pose.orientation().w());
        outMsg.add_pose()->CopyFrom(gazebo_pose);
    }
    return outMsg;
}

void ParseVisual(const gazebo::msgs::Visual& visual, ModelMsg &VRSimModel){

    ModelMsg VisualModel;

    if (!(visual.has_geometry() && visual.geometry().has_type())) {
        return;
    }
    
    VisualModel.set_name(visual.name());

    switch (visual.geometry().type()) {
        case gazebo::msgs::Geometry::BOX:
            VisualModel.mutable_box()->mutable_size()->set_x(visual.geometry().box().size().x());
            VisualModel.mutable_box()->mutable_size()->set_y(visual.geometry().box().size().z());
            VisualModel.mutable_box()->mutable_size()->set_z(visual.geometry().box().size().y());
            break;
        case gazebo::msgs::Geometry::CYLINDER:
            VisualModel.mutable_cylinder()->set_radius(visual.geometry().cylinder().radius());
            VisualModel.mutable_cylinder()->set_length(visual.geometry().cylinder().length());
            break;
        case gazebo::msgs::Geometry::SPHERE:
            VisualModel.mutable_sphere()->set_radius(visual.geometry().sphere().radius());
            break;
        case gazebo::msgs::Geometry::PLANE:
            VisualModel.mutable_plane()->mutable_normal()->set_x(visual.geometry().plane().normal().x());
            VisualModel.mutable_plane()->mutable_normal()->set_y(visual.geometry().plane().normal().y());
            VisualModel.mutable_plane()->mutable_normal()->set_z(visual.geometry().plane().normal().z());

            VisualModel.mutable_plane()->mutable_size()->set_x(visual.geometry().plane().size().x());
            VisualModel.mutable_plane()->mutable_size()->set_y(visual.geometry().plane().size().y());
            VisualModel.mutable_plane()->set_d(visual.geometry().plane().d());
            break;
        case gazebo::msgs::Geometry::MESH:;
            VisualModel.mutable_mesh()->set_filename(visual.geometry().mesh().filename());
            VisualModel.mutable_mesh()->mutable_scale()->set_x(visual.geometry().mesh().scale().x());
            VisualModel.mutable_mesh()->mutable_scale()->set_y(visual.geometry().mesh().scale().y());
            VisualModel.mutable_mesh()->mutable_scale()->set_z(visual.geometry().mesh().scale().z());
            // std::cout <<"\t\t" << visual.name() << " --> " << visual.geometry().mesh().filename() << std::endl;
            break;
        default:
            // Handle unsupported geometry types
            VRSimModel.set_empty(true);
            break;
    }

    // TODO have default material
    if (visual.has_material()){

        MaterialMsg material;
        if (visual.material().has_ambient()) {
            VisualModel.mutable_material()->mutable_ambient()->set_r(visual.material().ambient().r());
            VisualModel.mutable_material()->mutable_ambient()->set_g(visual.material().ambient().g());
            VisualModel.mutable_material()->mutable_ambient()->set_b(visual.material().ambient().b());
            VisualModel.mutable_material()->mutable_ambient()->set_a(visual.material().ambient().a());
        }
        if (visual.material().has_diffuse()) {
            VisualModel.mutable_material()->mutable_diffuse()->set_r(visual.material().diffuse().r());
            VisualModel.mutable_material()->mutable_diffuse()->set_g(visual.material().diffuse().g());
            VisualModel.mutable_material()->mutable_diffuse()->set_b(visual.material().diffuse().b());
            VisualModel.mutable_material()->mutable_diffuse()->set_a(visual.material().diffuse().a());
        }
        if (visual.material().has_specular()) {
            VisualModel.mutable_material()->mutable_specular()->set_r(visual.material().specular().r());
            VisualModel.mutable_material()->mutable_specular()->set_g(visual.material().specular().g());
            VisualModel.mutable_material()->mutable_specular()->set_b(visual.material().specular().b());
            VisualModel.mutable_material()->mutable_specular()->set_a(visual.material().specular().a());
        }
        if (visual.material().has_emissive()) {
            VisualModel.mutable_material()->mutable_emissive()->set_r(visual.material().emissive().r());
            VisualModel.mutable_material()->mutable_emissive()->set_g(visual.material().emissive().g());
            VisualModel.mutable_material()->mutable_emissive()->set_b(visual.material().emissive().b());
            VisualModel.mutable_material()->mutable_emissive()->set_a(visual.material().emissive().a());
        }
        VisualModel.mutable_material()->set_lighting(true);
    }

    VRSimModel.add_models()->CopyFrom(VisualModel);
}

void ParseCollision(const gazebo::msgs::Collision& collision, ModelMsg &VRSimModel){
    ModelMsg collision_model;
    collision_model.set_is_collision(true);
    collision_model.set_name(collision.name());

    if (collision.has_pose()){
        // Set position
        VRSimModel.mutable_position()->set_x(collision.pose().position().x());
        VRSimModel.mutable_position()->set_y(collision.pose().position().y());
        VRSimModel.mutable_position()->set_z(collision.pose().position().z());

        // Set orientation
        VRSimModel.mutable_orientation()->set_x(collision.pose().orientation().x());
        VRSimModel.mutable_orientation()->set_y(collision.pose().orientation().y());
        VRSimModel.mutable_orientation()->set_z(collision.pose().orientation().z());
        VRSimModel.mutable_orientation()->set_w(collision.pose().orientation().w());
    }

    switch (collision.geometry().type()) {
        case gazebo::msgs::Geometry::BOX:
            collision_model.mutable_box()->mutable_size()->set_x(collision.geometry().box().size().x());
            collision_model.mutable_box()->mutable_size()->set_y(collision.geometry().box().size().z());
            collision_model.mutable_box()->mutable_size()->set_z(collision.geometry().box().size().y());
            break;
        case gazebo::msgs::Geometry::CYLINDER:
            collision_model.mutable_cylinder()->set_radius(collision.geometry().cylinder().radius());
            collision_model.mutable_cylinder()->set_length(collision.geometry().cylinder().length());
            break;
        case gazebo::msgs::Geometry::SPHERE:
            collision_model.mutable_sphere()->set_radius(collision.geometry().sphere().radius());
            break;
        case gazebo::msgs::Geometry::PLANE:
            collision_model.mutable_plane()->mutable_normal()->set_x(collision.geometry().plane().normal().x());
            collision_model.mutable_plane()->mutable_normal()->set_y(collision.geometry().plane().normal().y());
            collision_model.mutable_plane()->mutable_normal()->set_z(collision.geometry().plane().normal().z());

            collision_model.mutable_plane()->mutable_size()->set_x(collision.geometry().plane().size().x());
            collision_model.mutable_plane()->mutable_size()->set_y(collision.geometry().plane().size().y());
            collision_model.mutable_plane()->set_d(collision.geometry().plane().d());
            break;
        case gazebo::msgs::Geometry::MESH:;
            collision_model.mutable_mesh()->set_filename(collision.geometry().mesh().filename());
            collision_model.mutable_mesh()->mutable_scale()->set_x(collision.geometry().mesh().scale().x());
            collision_model.mutable_mesh()->mutable_scale()->set_y(collision.geometry().mesh().scale().y());
            collision_model.mutable_mesh()->mutable_scale()->set_z(collision.geometry().mesh().scale().z());
            break;
        default:
            // Handle unsupported geometry types
            collision_model.set_empty(true);
            break;
    }

    VRSimModel.add_models()->CopyFrom(collision_model);
}

Light ParseLight(const gazebo::msgs::Light& light){

    Light vrLight;
    // std::cout << light.DebugString() << std::endl;

    vrLight.set_name(light.name());
    
    if (light.type() == gazebo::msgs::Light::LightType::Light_LightType_POINT){
        vrLight.set_type(Light::LightType::Light_LightType_POINT);
    }
    else if (light.type() == gazebo::msgs::Light::LightType::Light_LightType_SPOT){
        vrLight.set_type(Light::LightType::Light_LightType_SPOT);
    }
    else if (light.type() == gazebo::msgs::Light::LightType::Light_LightType_DIRECTIONAL){
        vrLight.set_type(Light::LightType::Light_LightType_DIRECTIONAL);
    }

    if (light.has_pose()) {
        vrLight.mutable_position()->set_x(light.pose().position().x());
        vrLight.mutable_position()->set_y(light.pose().position().y());
        vrLight.mutable_position()->set_z(light.pose().position().z());

        // Set orientation
        vrLight.mutable_orientation()->set_x(light.pose().orientation().x());
        vrLight.mutable_orientation()->set_y(light.pose().orientation().y());
        vrLight.mutable_orientation()->set_z(light.pose().orientation().z());
        vrLight.mutable_orientation()->set_w(light.pose().orientation().w());
    }

    if (light.has_diffuse()) {
        vrLight.mutable_diffuse()->set_r(light.diffuse().r());
        vrLight.mutable_diffuse()->set_g(light.diffuse().g());
        vrLight.mutable_diffuse()->set_b(light.diffuse().b());
        vrLight.mutable_diffuse()->set_a(light.diffuse().a());
    }
    if (light.has_specular()) {
        vrLight.mutable_specular()->set_r(light.specular().r());
        vrLight.mutable_specular()->set_g(light.specular().g());
        vrLight.mutable_specular()->set_b(light.specular().b());
        vrLight.mutable_specular()->set_a(light.specular().a());
    }

    if (light.has_direction()) {
        vrLight.mutable_direction()->set_x(light.direction().x());
        vrLight.mutable_direction()->set_y(light.direction().y());
        vrLight.mutable_direction()->set_z(light.direction().z());
    }

    if (light.has_range()){
        vrLight.set_range(light.range());
    }

    if (light.has_cast_shadows()){
        vrLight.set_cast_shadows(light.cast_shadows());
    }
    return vrLight;
}

ModelMsg ConvertGazeboLinkToModel(const gazebo::msgs::Link& gazeboModel) {
    ModelMsg VRSimModel;
    // Set name
    VRSimModel.set_name(gazeboModel.name());
    // Set position
    VRSimModel.mutable_position()->set_x(gazeboModel.pose().position().x());
    VRSimModel.mutable_position()->set_y(gazeboModel.pose().position().y());
    VRSimModel.mutable_position()->set_z(gazeboModel.pose().position().z());

    // Set orientation
    VRSimModel.mutable_orientation()->set_x(gazeboModel.pose().orientation().x());
    VRSimModel.mutable_orientation()->set_y(gazeboModel.pose().orientation().y());
    VRSimModel.mutable_orientation()->set_z(gazeboModel.pose().orientation().z());
    VRSimModel.mutable_orientation()->set_w(gazeboModel.pose().orientation().w());
    // Determine the type of geometry and set accordingly
    for (const gazebo::msgs::Visual& visual : gazeboModel.visual()) {
        ParseVisual(visual, VRSimModel);
    }
    for (const gazebo::msgs::Collision& collision : gazeboModel.collision()) {
        ParseCollision(collision, VRSimModel);
    }

    return VRSimModel;
}

ModelMsg ConvertGazeboModelToVRSim(const gazebo::msgs::ModelMsg& gazeboModel) {
    ModelMsg VRSimModel;
    // Set name
    VRSimModel.set_name(gazeboModel.name());
    VRSimModel.set_is_static(gazeboModel.is_static());

    // Set position
    VRSimModel.mutable_position()->set_x(gazeboModel.pose().position().x());
    VRSimModel.mutable_position()->set_y(gazeboModel.pose().position().y());
    VRSimModel.mutable_position()->set_z(gazeboModel.pose().position().z());

    if (gazeboModel.has_scale()) {
        VRSimModel.mutable_scale()->set_x(gazeboModel.scale().x());
        VRSimModel.mutable_scale()->set_y(gazeboModel.scale().y());
        VRSimModel.mutable_scale()->set_z(gazeboModel.scale().z());              
    }
    // Set orientation
    VRSimModel.mutable_orientation()->set_x(gazeboModel.pose().orientation().x());
    VRSimModel.mutable_orientation()->set_y(gazeboModel.pose().orientation().y());
    VRSimModel.mutable_orientation()->set_z(gazeboModel.pose().orientation().z());
    VRSimModel.mutable_orientation()->set_w(gazeboModel.pose().orientation().w());
    // Determine the type of geometry and set accordingly
    for (const gazebo::msgs::Visual& visual : gazeboModel.visual()) {
        ParseVisual(visual,VRSimModel);
    }

    // Recursively convert nested models
    for (const auto& nestedModel : gazeboModel.model()) {
        // std::cout <<"\t"<< nestedModel.name() << "  --  " << gazeboModel.is_static() << std::endl;
        VRSimModel.add_models()->CopyFrom(ConvertGazeboModelToVRSim(nestedModel));
    }

    for (const auto& gazeboLink : gazeboModel.link()) {
        // ModelMsg linkModel = ConvertGazeboLinkToModel(gazeboLink);
        // std::cout <<"\t"<< gazeboLink.name() << "  --  " << gazeboModel.is_static() << std::endl;

        VRSimModel.add_models()->CopyFrom(ConvertGazeboLinkToModel(gazeboLink));
    }

    return VRSimModel;
}