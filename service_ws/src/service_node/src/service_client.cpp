#include <chrono>
#include <cinttypes>
#include <functional>
#include <memory>

#include "calculator_interfaces/srv/calculate.hpp"
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

class CalculatorClient : public rclcpp::Node
{
public:
  using Calculate = calculator_interfaces::srv::Calculate;

  CalculatorClient()
  : Node("calculator_client")
  {
    client_ = this->create_client<Calculate>("calculate");
    // 创建客户端后等待服务上线，再发送一次请求。
    if (wait_for_server()) {
      send_request();
    }
  }

private:
  // 每次最多等待一秒，直到发现服务或节点被中断。
  bool wait_for_server()
  {
    while (!client_->wait_for_service(1s)) {
      if (!rclcpp::ok()) {
        return false;
      }
      RCLCPP_INFO(this->get_logger(), "等待服务 calculate 上线...");
    }
    return true;
  }

  void send_request()
  {
    auto request = std::make_shared<Calculate::Request>();
    request->a = 10;
    request->b = 5;
    request->operation = "/";

    RCLCPP_INFO(this->get_logger(), "发送请求：%" PRId64 " %s %" PRId64,
      request->a, request->operation.c_str(), request->b);
    // 发送后立即返回；响应到达后，由执行器调用绑定的成员函数。
    client_->async_send_request(
      request,
      std::bind(&CalculatorClient::handle_response, this, std::placeholders::_1));
  }

  void handle_response(rclcpp::Client<Calculate>::SharedFuture future)
  {
    // 进入响应回调时，future 已经就绪，可以直接取出响应。
    auto response = future.get();
    if (response->success) {
      RCLCPP_INFO(this->get_logger(), "计算结果：%f", response->result);
    } else {
      RCLCPP_WARN(this->get_logger(), "计算失败：%s", response->message.c_str());
    }
  }

  rclcpp::Client<Calculate>::SharedPtr client_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CalculatorClient>();
  // 持续处理响应回调，按 Ctrl+C 退出。
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}

// Git 练习：观察工作区和暂存区

//进行再次git push测试