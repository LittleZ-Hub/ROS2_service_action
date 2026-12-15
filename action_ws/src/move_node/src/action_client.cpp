#include <chrono>
#include <functional>
#include <future>
#include <memory>

#include "move_interfaces/action/move.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

using namespace std::chrono_literals;

class MoveClient : public rclcpp::Node
{
public:
  using Move = move_interfaces::action::Move;
  using GoalHandle = rclcpp_action::ClientGoalHandle<Move>;

  MoveClient()
  : Node("move_client")
  {
    client_ = rclcpp_action::create_client<Move>(this, "move");
    if (wait_for_server()) {
      send_goal();
    }
  }

private:
  bool wait_for_server()
  {
    while (!client_->wait_for_action_server(1s)) {
      if (!rclcpp::ok()) {
        return false;
      }
      RCLCPP_INFO(this->get_logger(), "等待动作服务端 move 上线...");
    }
    return true;
  }

  void send_goal()
  {
    Move::Goal goal;
    goal.target_distance = 5.0;

    // 分别登记：目标是否被接受、执行进度、最终结果。
    rclcpp_action::Client<Move>::SendGoalOptions options;
    options.goal_response_callback = std::bind(
      &MoveClient::goal_response_callback, this, std::placeholders::_1);
    options.feedback_callback = std::bind(
      &MoveClient::feedback_callback, this,
      std::placeholders::_1, std::placeholders::_2);
    options.result_callback = std::bind(
      &MoveClient::result_callback, this, std::placeholders::_1);

    // 发起目标后立即返回；main() 中的 spin() 负责驱动上述回调。
    client_->async_send_goal(goal, options);
    RCLCPP_INFO(this->get_logger(), "发送目标：前进 %.1f 米", goal.target_distance);
  }

  // ROS2 Foxy 的目标响应回调接收 shared_future。
  void goal_response_callback(std::shared_future<GoalHandle::SharedPtr> future)
  {
    auto goal_handle = future.get();
    if (goal_handle) {
      RCLCPP_INFO(this->get_logger(), "服务端已接受目标");
    } else {
      RCLCPP_WARN(this->get_logger(), "服务端拒绝了目标");
    }
  }

  // 服务端每发布一次反馈，这个回调就有机会执行一次。
  void feedback_callback(
    GoalHandle::SharedPtr,
    const std::shared_ptr<const Move::Feedback> feedback)
  {
    RCLCPP_INFO(this->get_logger(), "收到反馈：已前进 %.1f 米",
      feedback->current_distance);
  }

  // 任务结束后，读取最终状态和结果；回调结束后节点仍继续 spin。
  void result_callback(const GoalHandle::WrappedResult & result)
  {
    switch (result.code) {
      case rclcpp_action::ResultCode::SUCCEEDED:
        RCLCPP_INFO(this->get_logger(), "任务成功：%s，最终距离 %.1f 米",
          result.result->message.c_str(), result.result->final_distance);
        break;
      case rclcpp_action::ResultCode::CANCELED:
        RCLCPP_INFO(this->get_logger(), "任务已取消，最终距离 %.1f 米",
          result.result->final_distance);
        break;
      case rclcpp_action::ResultCode::ABORTED:
        RCLCPP_WARN(this->get_logger(), "任务被中止");
        break;
      default:
        RCLCPP_WARN(this->get_logger(), "未知结果状态");
        break;
    }
  }

  rclcpp_action::Client<Move>::SharedPtr client_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<MoveClient>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
