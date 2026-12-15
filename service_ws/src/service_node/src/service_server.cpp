#include <cinttypes>
#include <functional>
#include <memory>

#include "calculator_interfaces/srv/calculate.hpp"
#include "rclcpp/rclcpp.hpp"

class CalculatorServer : public rclcpp::Node
{
public:
  using Calculate = calculator_interfaces::srv::Calculate;

  CalculatorServer()
  : Node("calculator_server")
  {
    // 将服务回调绑定到当前对象的成员函数。
    service_ = this->create_service<Calculate>(
      "calculate",
      std::bind(&CalculatorServer::handle_request, this,
        std::placeholders::_1, std::placeholders::_2));
    RCLCPP_INFO(this->get_logger(), "服务 calculate 已启动，等待请求...");
  }

private:
  void handle_request(
    const std::shared_ptr<Calculate::Request> request,
    std::shared_ptr<Calculate::Response> response)
  {
    response->success = true;
    response->message = "计算成功";

    if (request->operation == "+") {
      response->result = request->a + request->b;
    } else if (request->operation == "-") {
      response->result = request->a - request->b;
    } else if (request->operation == "*") {
      response->result = request->a * request->b;
    } else if (request->operation == "/") {
      if (request->b == 0) {
        response->success = false;
        response->result = 0.0;
        response->message = "除数不能为零";
      } else {
        response->result = static_cast<double>(request->a) / request->b;
      }
    } else {
      response->success = false;
      response->result = 0.0;
      response->message = "不支持的运算符，请使用 +、-、* 或 /";
    }

    RCLCPP_INFO(this->get_logger(), "收到请求：%" PRId64 " %s %" PRId64,
      request->a, request->operation.c_str(), request->b);
    if (response->success) {
      RCLCPP_INFO(this->get_logger(), "计算结果：%f", response->result);
    } else {
      RCLCPP_WARN(this->get_logger(), "%s", response->message.c_str());
    }
  }

  // 保存服务对象，使它在节点运行期间一直存在。
  rclcpp::Service<Calculate>::SharedPtr service_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CalculatorServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
