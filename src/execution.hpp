#pragma once

#include <px4_ros2/components/mode_executor.hpp>

class VisualFollowMeExecutor : public px4_ros2::ModeExecutorBase
{
public:
    explicit VisualFollowMeExecutor(VisualFollowMeMode &mode)
        : ModeExecutorBase(
              Settings{}.activate(Settings::Activation::ActivateImmediately),
              mode)
    {
    }

    void onActivate() override
    {
        RCLCPP_INFO(node().get_logger(),
                    "Executor activated");

        waitReadyToArm(
            [this](Result result)
            {
                if (result != Result::Success) {
                    RCLCPP_ERROR(node().get_logger(),
                                 "Vehicle not ready to arm");
                    return;
                }

                arm(
                    [this](Result result)
                    {
                        if (result != Result::Success) {
                            RCLCPP_ERROR(node().get_logger(),
                                         "Arming failed");
                            return;
                        }

                        RCLCPP_INFO(node().get_logger(),
                                    "Vehicle armed");

                        scheduleMode(
                            ownedMode().id(),
                            [this](Result result)
                            {
                                if (result == Result::Success) {
                                    RCLCPP_INFO(
                                        node().get_logger(),
                                        "VisualFollowMe mode activated");
                                } else {
                                    RCLCPP_ERROR(
                                        node().get_logger(),
                                        "Failed to activate mode");
                                }
                            });
                    });
            });
    }

    void onDeactivate(DeactivateReason reason) override
    {
        RCLCPP_INFO(node().get_logger(),
                    "Executor deactivated");
    }
};