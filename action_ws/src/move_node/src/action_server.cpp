#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <memory>

#include "move_interfaces/action/move.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

using namespace std::chrono_literals;

class MoveServer : public rclcpp::Node
{
public:
  using Move = move_interfaces::action::Move;
  using GoalHandle = rclcpp_action::ServerGoalHandle<Move>;

  MoveServer()
  : Node("move_server")
  {
    action_server_ = rclcpp_action::create_server<Move>(
      this,
      "move",
      std::bind(&MoveServer::handle_goal, this,
        std::placeholders::_1, std::placeholders::_2),
      std::bind(&MoveServer::handle_cancel, this, std::placeholders::_1),
      std::bind(&MoveServer::handle_accepted, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(), "动作服务端 move 已启动，等待目标...");
  }

private:
  // 1. 决定是否接受目标；接受目标并不代表任务已经完成。
  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID &,
    std::shared_ptr<const Move::Goal> goal)
  {
    RCLCPP_INFO(this->get_logger(), "收到目标：前进 %.1f 米", goal->target_distance);

    // 本例一次只执行一个目标，目标距离必须为有限正数。
    if (goal_handle_ || !std::isfinite(goal->target_distance) ||
      goal->target_distance <= 0.0)
    {
      RCLCPP_WARN(this->get_logger(), "拒绝目标：正在执行任务或目标距离无效");
      return rclcpp_action::GoalResponse::REJECT;
    }

    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
  }

  // 2. 同意取消；实际停止任务并返回结果在 execute_step() 中完成。
  rclcpp_action::CancelResponse handle_cancel(
    const std::shared_ptr<GoalHandle>)
  {
    RCLCPP_INFO(this->get_logger(), "收到取消请求");
    return rclcpp_action::CancelResponse::ACCEPT;
  }

  // 3. 保存这次任务的句柄，启动定时器模拟前进。
  void handle_accepted(const std::shared_ptr<GoalHandle> goal_handle)
  {
    goal_handle_ = goal_handle;
    current_distance_ = 0.0;

    timer_ = this->create_wall_timer(
      1s, std::bind(&MoveServer::execute_step, this));
  }

  // 4. 每次只前进一步，快速返回，执行器才能继续处理取消等事件。
  void execute_step()
  {
    if (goal_handle_->is_canceling()) {
      auto result = std::make_shared<Move::Result>();
      result->final_distance = current_distance_;
      result->message = "移动已取消";
      goal_handle_->canceled(result);

      timer_->cancel();
      goal_handle_.reset();
      RCLCPP_INFO(this->get_logger(), "任务已取消，最终距离 %.1f 米", current_distance_);
      return;
    }

    const double target = goal_handle_->get_goal()->target_distance;
    current_distance_ = std::min(current_distance_ + 1.0, target);

    auto feedback = std::make_shared<Move::Feedback>();
    feedback->current_distance = current_distance_;
    goal_handle_->publish_feedback(feedback);
    RCLCPP_INFO(this->get_logger(), "当前距离：%.1f 米", current_distance_);

    if (current_distance_ >= target) {
      auto result = std::make_shared<Move::Result>();
      result->final_distance = current_distance_;
      result->message = "已到达目标距离";
      goal_handle_->succeed(result);

      timer_->cancel();
      goal_handle_.reset();
      RCLCPP_INFO(this->get_logger(), "任务成功完成");
    }
  }

  rclcpp_action::Server<Move>::SharedPtr action_server_;
  std::shared_ptr<GoalHandle> goal_handle_;
  rclcpp::TimerBase::SharedPtr timer_;
  double current_distance_ = 0.0;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<MoveServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
