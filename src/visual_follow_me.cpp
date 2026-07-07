//====================================================HEADERS AND GLOBALS======================================================================
#include <px4_ros2/components/mode.hpp>
#include <px4_ros2/components/node_with_mode.hpp>
#include <px4_ros2/control/setpoint_types/multicopter/goto.hpp>
#include <px4_ros2/odometry/local_position.hpp>
#include <px4_ros2/control/peripheral_actuators.hpp>

#include <map>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <chrono>
#include <Eigen/Eigen> // Required for Eigen::Vector3f

#include "std_msgs/msg/int32_multi_array.hpp" 
//#include "keyboard_msgs/msg/key.hpp"
#include "geometry_msgs/msg/point_stamped.hpp" // Added missing header
#include <px4_msgs/msg/vehicle_command.hpp>



#define DEBUG

static const std::string kModeName = "drone_system";

#ifdef GIMBAL_CONTROL
float yaw_deg = 0;
float pitch_deg = 0;
#endif

//============================================================== MODE CLASS CONSTRUCTOR ==================================================================
class VisualFollowMeMode : public px4_ros2::ModeBase
{
public:
  explicit VisualFollowMeMode(rclcpp::Node& node)
    : ModeBase(node, Settings{"VisualFollowMe"}.preventArming(false))
  {
    std::cout << "============== Initializing Constructor for OFFBOARD MODE ===============" << std::endl;

#ifdef POS_SRC_IS_GENERATED
    VisualFollowMeMode::request_gimbal_control();

    // {row_center(int), column_center(int), trackingActive(bool)}
    subscription_ = node.create_subscription<std_msgs::msg::Int32MultiArray>(
      "object_position", 10,
      std::bind(&VisualFollowMeMode::gimbal_control_callback, this, std::placeholders::_1));
#else

    std::cout << "============== RUNNING IN SIMULATION MODE ===============" << std::endl;
    // Subscriber to receive pointstamped message from the car
    subscription_ = node.create_subscription<geometry_msgs::msg::PointStamped>(
      "/car/position", 10,
      std::bind(&VisualFollowMeMode::update_target_position_to_ned, this, std::placeholders::_1));
    
#endif

    // -------------------------- PX4 ROS2 INTERFACE LIBRARY INITIALIZATION
    _goto_setpoint = std::make_shared<px4_ros2::MulticopterGotoSetpointType>(*this);
    _vehicle_local_position = std::make_shared<px4_ros2::OdometryLocalPosition>(*this);

    _vehicle_command_pub = node.create_publisher<px4_msgs::msg::VehicleCommand>(
                              "/fmu/in/vehicle_command", 100);
  }

  void onActivate() override { _target_set = false; }
  void onDeactivate() override {}

//======================================================== Drone Control ======================================================================================

  void updateSetpoint(float dt_s) override
  { 
    #ifdef DEBUG
    RCLCPP_INFO(node().get_logger(), "Received car position: [%.2f, %.2f, %.2f]", received_position_in_ned[0], received_position_in_ned[1], received_position_in_ned[2]);
    #endif

    if(!_target_set) {
      _target_position = received_position_in_ned;
    }
    _goto_setpoint->update(_target_position);
  }

private:

#ifdef POS_SRC_IS_GENERATED 
  void gimbal_control_callback(const std_msgs::msg::Int32MultiArray::SharedPtr msg)
  {
      if (msg->data.size() < 3) return; // Fixed out-of-bounds safety check (needs at least 3 elements)

      // Convert pixels to angles (Example: -45 to +45 degrees)
      isTracking = msg->data[2];
      if(isTracking == 1) { // 0 : notTracking
        yaw_deg = (static_cast<float>(msg->data[0]) / 1280.0f * 160.0f) - 80.0f;
        pitch_deg = 45.0f - (static_cast<float>(msg->data[1]) / 720.0f * 90.0f);

        RCLCPP_INFO(node().get_logger(), "Tracking");
      }
      else {
        yaw_deg = 0.0f;
        pitch_deg = 0.0f;
      }

      px4_msgs::msg::VehicleCommand cmd{};
      cmd.timestamp = this->node().get_clock()->now().nanoseconds() / 1000;
      
      cmd.command = px4_msgs::msg::VehicleCommand::VEHICLE_CMD_DO_GIMBAL_MANAGER_PITCHYAW;
      cmd.param1 = pitch_deg; // PITCH
      cmd.param2 = yaw_deg;   // YAW
      cmd.param3 = 9.0f;      // Pitch Rate
      cmd.param4 = 9.0f;      // Yaw Rate
      cmd.param5 = 0.0f;      // Flags (Neutral frame)
      
      cmd.target_system = 1;
      cmd.target_component = 1; 
      cmd.source_system = 1;
      cmd.source_component = 1;
      cmd.from_external = true;

      _vehicle_command_pub->publish(cmd);
  }

  void request_gimbal_control() {
    px4_msgs::msg::VehicleCommand cmd{};
    cmd.timestamp = this->node().get_clock()->now().nanoseconds() / 1000;
    cmd.command = px4_msgs::msg::VehicleCommand::VEHICLE_CMD_DO_GIMBAL_MANAGER_CONFIGURE;
    
    cmd.param1 = 1.0f;  // Sysid of the manager
    cmd.param2 = 1.0f;  // Compid of the manager
    cmd.param3 = -1.0f; // Primary control
    cmd.param4 = -1.0f; // Secondary control
    
    cmd.target_system = 1;
    cmd.target_component = 1;
    cmd.source_system = 1;
    cmd.source_component = 1;
    cmd.from_external = true;

    _vehicle_command_pub->publish(cmd);
  }
#endif

  // Callback mapping incoming /car/position points to the member variable 
  void update_target_position_to_ned(const geometry_msgs::msg::PointStamped::SharedPtr msg) {
      // Safely assign data to class variable matrix
      received_position_in_ned = Eigen::Vector3f( msg->point.x,  msg->point.y, - 20.0f);

      has_received_position_ = true;
  }

//==================PRIVATE VARIABLES==============================================================================================================================

    Eigen::Vector3f received_position_in_ned{0.f, 0.f, 0.f};
    bool has_received_position_ = false;

    std::shared_ptr<px4_ros2::MulticopterGotoSetpointType> _goto_setpoint;
    std::shared_ptr<px4_ros2::OdometryLocalPosition> _vehicle_local_position;

    // FIXED: Changed to generic SubscriptionBase because it switches types depending on compilation macro
    rclcpp::SubscriptionBase::SharedPtr subscription_;
    rclcpp::Publisher<px4_msgs::msg::VehicleCommand>::SharedPtr _vehicle_command_pub;

    Eigen::Vector3f _target_position{0.f, 0.f, 0.f};
    bool _target_set{false};

    rclcpp::TimerBase::SharedPtr timer_;
    bool isTracking = false;
};

using VisualFollowMeNode = px4_ros2::NodeWithMode<VisualFollowMeMode>;

int main(int argc, char* argv[])
{  std::this_thread::sleep_for(std::chrono::seconds(30));  rclcpp::init(argc, argv);
  std::cout << "============== NOW GOING TO EXECUTE FOLLOW ME MODE ===============" << std::endl;
  rclcpp::spin(std::make_shared<VisualFollowMeNode>("visual_follow_me", true));
  rclcpp::shutdown();
  return 0;
}