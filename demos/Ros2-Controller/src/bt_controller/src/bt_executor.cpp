#include <behaviortree_ros2/bt_action_node.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rclcpp/executors.hpp>
#include <behaviortree_ros2/tree_execution_server.hpp>
#include <behaviortree_cpp/loggers/bt_cout_logger.h>
#include <rclcpp_action/rclcpp_action.hpp>
#include "behavior_tree_moveit2_nodes/bt_moveit2_nodes.hpp"

// #include <control_msgs/msg/gripper_command.hpp>
#include <control_msgs/action/gripper_command.hpp>


#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2/LinearMath/Matrix3x3.h"

#include <thread>
#include <atomic>

using namespace BT;

class PrintValue : public BT::SyncActionNode
{
public:
  PrintValue(const std::string& name, const BT::NodeConfig& config)
    : BT::SyncActionNode(name, config)
  {}

  BT::NodeStatus tick() override
  {
    std::string msg;
    if(getInput("message", msg))
    {
      std::cout << "PrintValue: " << msg << std::endl;
      return NodeStatus::SUCCESS;
    }
    else
    {
      std::cout << "PrintValue FAILED " << std::endl;
      return NodeStatus::FAILURE;
    }
  }

  static BT::PortsList providedPorts()
  {
    return { BT::InputPort<std::string>("message") };
  }
};

class GripperCommandAction : public BT::StatefulActionNode
{
  public:


  using GripperCommand = control_msgs::action::GripperCommand;

  // using GripperCommand = control_msgs::msg::GripperCommand;

  
  GripperCommandAction(const std::string& name, const BT::NodeConfig& config,
                       std::shared_ptr<rclcpp::Node> node)
      : BT::StatefulActionNode(name, config), node_(node)
  {

    Expected<std::string> ns =
        getInput<std::string>("ns");

    if (!ns) {
      throw BT::RuntimeError("missing required input [ns]: ",
                             ns.error());
    }

    Expected<std::string> cmdIn =
        getInput<std::string>("cmd_name");
    std::string cmd = "gripper_cmd";
    if (cmdIn) {
      cmd = cmdIn.value();
    }
    cmd = ns.value() + "/" + cmd;
    std::cout << "Namespace -> " << cmd << std::endl;
    client_ = rclcpp_action::create_client<GripperCommand>(node_, cmd);
  }

  static BT::PortsList providedPorts()
  {
    return {
        BT::InputPort<std::string>("ns"),
        BT::InputPort<std::string>("cmd_name"),
        BT::InputPort<double>("position"),
        BT::InputPort<double>("max_effort")
    };
  }

  BT::NodeStatus onStart() override
  {
    if (!client_->wait_for_action_server(std::chrono::seconds(5)))
    {
      RCLCPP_ERROR(node_->get_logger(), "Action server not available");
      return BT::NodeStatus::FAILURE;
    }

    double position;
    if (!getInput("position", position))
    {
      throw BT::RuntimeError("Missing required input [position]");
    }

    double max_effort = 0.0;
    getInput("max_effort", max_effort);  // optional

    auto goal_msg = GripperCommand::Goal();
    goal_msg.command.position = position;
    goal_msg.command.max_effort = max_effort;

    auto send_goal_options = rclcpp_action::Client<GripperCommand>::SendGoalOptions();
    send_goal_options.result_callback = 
      [this](const rclcpp_action::ClientGoalHandle<GripperCommand>::WrappedResult& result) {
        switch (result.code)
        {
          case rclcpp_action::ResultCode::SUCCEEDED:
            RCLCPP_INFO(node_->get_logger(), "Gripper action succeeded");
            execute_success_ = true;
            break;
          default:
            RCLCPP_ERROR(node_->get_logger(), "Gripper action failed");
            execute_success_ = false;
            break;
        }
        is_running_ = false;
      };

    client_->async_send_goal(goal_msg, send_goal_options);

    is_running_ = true;
    execute_success_ = false;

    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override
  {
    return is_running_ ? BT::NodeStatus::RUNNING
                       : (execute_success_ ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE);
  }

  void onHalted() override
  {
    // Optional: cancel goal if needed
    if (is_running_ && client_)
    {
      client_->async_cancel_all_goals();
    }
    is_running_ = false;
  }

private:
  std::shared_ptr<rclcpp::Node> node_;
  rclcpp_action::Client<GripperCommand>::SharedPtr client_;
  std::atomic<bool> is_running_{false};
  std::atomic<bool> execute_success_{false};
};


class DriveForDuration : public BT::StatefulActionNode {
public:
  DriveForDuration(const std::string& name, const BT::NodeConfig& config,
                   const std::shared_ptr<rclcpp::Node> nh)
      : StatefulActionNode(name, config), node_(nh) {
    pub_ = node_->create_publisher<geometry_msgs::msg::Twist>("/diff_drive_controller/cmd_vel_unstamped", 10);
  }

  static BT::PortsList providedPorts() {
    return {
      BT::InputPort<double>("linear_vel"),
      BT::InputPort<double>("angular_vel"),
      BT::InputPort<double>("duration")
    };
  }

  BT::NodeStatus onStart() override {
    getInput("linear_vel", linear_vel_);
    getInput("angular_vel", angular_vel_);
    getInput("duration", duration_);
    start_time_ = node_->now();
    running_ = true;

    twist_.linear.x = linear_vel_;
    twist_.angular.z = angular_vel_;
    pub_->publish(twist_);

    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override {
    rclcpp::Duration elapsed = node_->now() - start_time_;
    if (elapsed.seconds() >= duration_) {
      twist_ = geometry_msgs::msg::Twist(); // Stop
      pub_->publish(twist_);
      return BT::NodeStatus::SUCCESS;
    }

    pub_->publish(twist_);
    return BT::NodeStatus::RUNNING;
  }

  void onHalted() override {
    twist_ = geometry_msgs::msg::Twist(); // Stop
    pub_->publish(twist_);
  }

private:
  std::shared_ptr<rclcpp::Node> node_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
  geometry_msgs::msg::Twist twist_;
  rclcpp::Time start_time_;
  bool running_;
  double linear_vel_;
  double angular_vel_;
  double duration_;
};

class DriveDistance : public BT::StatefulActionNode {
public:
  DriveDistance(const std::string& name, const BT::NodeConfig& config,
                const std::shared_ptr<rclcpp::Node> nh)
      : StatefulActionNode(name, config), node_(nh) {
    pub_ = node_->create_publisher<geometry_msgs::msg::Twist>("/diff_drive_controller/cmd_vel_unstamped", 10);
    sub_ = node_->create_subscription<nav_msgs::msg::Odometry>(
      "/odom", 10, std::bind(&DriveDistance::odomCallback, this, std::placeholders::_1));
  }

  static BT::PortsList providedPorts() {
    return {
      BT::InputPort<double>("distance"),
      BT::InputPort<double>("speed")
    };
  }

  BT::NodeStatus onStart() override {
    getInput("distance", target_distance_);
    getInput("speed", speed_);
    start_received_ = false;
    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override {
    if (!start_received_) return BT::NodeStatus::RUNNING;

    double dist = std::hypot(pos_x_ - start_x_, pos_y_ - start_y_);
    if (dist >= target_distance_) {
      pub_->publish(geometry_msgs::msg::Twist());  // stop
      return BT::NodeStatus::SUCCESS;
    }

    geometry_msgs::msg::Twist cmd;
    cmd.linear.x = speed_;
    pub_->publish(cmd);
    return BT::NodeStatus::RUNNING;
  }

  void onHalted() override {
    pub_->publish(geometry_msgs::msg::Twist());
  }

private:
  void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg) {
    pos_x_ = msg->pose.pose.position.x;
    pos_y_ = msg->pose.pose.position.y;

    if (!start_received_) {
      start_x_ = pos_x_;
      start_y_ = pos_y_;
      start_received_ = true;
    }
  }

  std::shared_ptr<rclcpp::Node> node_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr sub_;

  double target_distance_;
  double speed_;
  double start_x_, start_y_;
  double pos_x_, pos_y_;
  bool start_received_;
};

class RotateRelative : public BT::StatefulActionNode {
public:
  RotateRelative(const std::string& name, const BT::NodeConfig& config,
                 const std::shared_ptr<rclcpp::Node> nh)
      : StatefulActionNode(name, config), node_(nh) {
    pub_ = node_->create_publisher<geometry_msgs::msg::Twist>("/diff_drive_controller/cmd_vel_unstamped", 10);
    sub_ = node_->create_subscription<nav_msgs::msg::Odometry>(
      "/odom", 10, std::bind(&RotateRelative::odomCallback, this, std::placeholders::_1));
  }

  static BT::PortsList providedPorts() {
    return {
      BT::InputPort<double>("angle_deg"),
      BT::InputPort<double>("angular_speed")
    };
  }

  BT::NodeStatus onStart() override {
    getInput("angle_deg", target_angle_deg_);
    getInput("angular_speed", angular_speed_);
    start_angle_ = std::nullopt;
    return BT::NodeStatus::RUNNING;
  }

  BT::NodeStatus onRunning() override {
    if (!start_angle_) return BT::NodeStatus::RUNNING;

    double angle_diff = shortest_angular_distance(*start_angle_, current_yaw_);
    if (std::abs(angle_diff) >= std::abs(deg2rad(target_angle_deg_))) {
      pub_->publish(geometry_msgs::msg::Twist());
      return BT::NodeStatus::SUCCESS;
    }

    geometry_msgs::msg::Twist cmd;
    cmd.angular.z = angular_speed_ * sign(target_angle_deg_);
    pub_->publish(cmd);
    return BT::NodeStatus::RUNNING;
  }

  void onHalted() override {
    pub_->publish(geometry_msgs::msg::Twist());
  }

private:
  void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg) {
    double yaw = getYawFromQuat(msg->pose.pose.orientation);
    current_yaw_ = yaw;
    if (!start_angle_) {
      start_angle_ = yaw;
    }
  }

  double getYawFromQuat(const geometry_msgs::msg::Quaternion& q) {
    tf2::Quaternion quat(q.x, q.y, q.z, q.w);
    double roll, pitch, yaw;
    tf2::Matrix3x3(quat).getRPY(roll, pitch, yaw);
    return yaw;
  }

  double deg2rad(double deg) { return deg * M_PI / 180.0; }
  double sign(double x) { return (x >= 0) ? 1.0 : -1.0; }

  double shortest_angular_distance(double from, double to) {
    double result = to - from;
    while (result > M_PI) result -= 2 * M_PI;
    while (result < -M_PI) result += 2 * M_PI;
    return result;
  }

  std::shared_ptr<rclcpp::Node> node_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr sub_;

  double target_angle_deg_;
  double angular_speed_;
  double current_yaw_;
  std::optional<double> start_angle_;
};


class BTExecutionServer : public BT::TreeExecutionServer
{
public:
  BTExecutionServer(const rclcpp::NodeOptions& options) : TreeExecutionServer(options)
  {
    auto node = this->node();

    factory().registerNodeType<GripperCommandAction>("GripperCommand", node);

    factory().registerNodeType<DriveForDuration>("DriveForDuration", node);
    factory().registerNodeType<DriveDistance>("DriveDistance", node);
    factory().registerNodeType<RotateRelative>("RotateRelative", node);



    factory().registerNodeType<PrintValue>("PrintValue");
    factory().registerNodeType<bt_moveit2_nodes::PrintPose>("PrintPose");

    factory().registerNodeType<bt_moveit2_nodes::SetPose>("SetPose");

    factory().registerNodeType<bt_moveit2_nodes::ExecutePlan>("ExecutePlan", node);
    factory().registerNodeType<bt_moveit2_nodes::MoveToPose>("MoveToPose", node);
    factory().registerNodeType<bt_moveit2_nodes::PlanToPose>("PlanToPose", node);
    factory().registerNodeType<bt_moveit2_nodes::PlanToPoseCartesian>("PlanToPoseCartesian", node);





    // Note that the callback above and the execution of the tree accessing the
    // global blackboard happen in two different threads.
    // The former runs in the MultiThreadedExecutor, while the latter in the thread created
    // by TreeExecutionServer. But this is OK because the blackboard is thread-safe.
  }

  void onTreeCreated(BT::Tree& tree) override
  {
    logger_cout_ = std::make_shared<BT::StdCoutLogger>(tree);
  }

  std::optional<std::string> onTreeExecutionCompleted(BT::NodeStatus status,
                                                      bool was_cancelled) override
  {
    // NOT really needed, even if logger_cout_ may contain a dangling pointer of the tree
    // at this point
    logger_cout_.reset();
    return std::nullopt;
  }

private:
  std::shared_ptr<BT::StdCoutLogger> logger_cout_;
//   rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_;
};

int main(int argc, char* argv[])
{
    rclcpp::init(argc, argv);

    rclcpp::NodeOptions options;
    auto action_server = std::make_shared<BTExecutionServer>(options);

    // TODO: This workaround is for a bug in MultiThreadedExecutor where it can deadlock when spinning without a timeout.
    // Deadlock is caused when Publishers or Subscribers are dynamically removed as the node is spinning.
    rclcpp::executors::MultiThreadedExecutor exec(rclcpp::ExecutorOptions(), 0, false,
                                                    std::chrono::milliseconds(250));
    exec.add_node(action_server->node());
    exec.spin();
    exec.remove_node(action_server->node());

    rclcpp::shutdown();
}