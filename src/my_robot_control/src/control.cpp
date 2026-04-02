#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "yolov8_msgs/msg/yolov8_inference.hpp"

class MyCustomNode : public rclcpp::Node // MODIFY NAME
{
public:
    MyCustomNode() : Node("control_node") // MODIFY NAME
    {
        /*laser_subscriber_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
            "scan",
            10,
            std::bind(&MyCustomNode::callbackLaserScan, this, std::placeholders::_1));
        */
        controller_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);
        yolo_subscriber_ = this->create_subscription<yolov8_msgs::msg::Yolov8Inference>(
            "/Yolov8_Inference",
            10,
            std::bind(&MyCustomNode::callbackYoloDetections, this, std::placeholders::_1));
        
        RCLCPP_INFO(this->get_logger(), "Controller Node Started, waiting for YOLO...");

    }

private:
    /*void callbackLaserScan(const sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        geometry_msgs::msg::Twist turn_left_msg;
        // have to read the sensor readings and based on the readings, decide whether to move forward, turn left or turn right
        if (msg->ranges[0] < 1.0) // if there is an obstacle in front of the robot
        {
            RCLCPP_INFO(this->get_logger(), "Obstacle detected! Turning left.");
            // code to turn left
            turn_left_msg.linear.x = 0.0;
            turn_left_msg.angular.z = 0.5;
            controller_pub_->publish(turn_left_msg);
        }
        else
        {
            RCLCPP_INFO(this->get_logger(), "No obstacles detected! Moving forward.");
            // code to move forward
        }
    }*/

    void callbackYoloDetections(const yolov8_msgs::msg::Yolov8Inference::SharedPtr msg)
    {
        // code to process the yolo detections and decide whether to stop the robot or not
        if (!msg->yolov8_inference.empty()) // if there are any detections
        {
            // Loop through detections to find a specific class, like 'person'
            for (const auto & detection : msg->yolov8_inference)
            {
                // Only alert if it's a person AND we are more than 80% sure
                if (detection.class_name == "person" && detection.conf > 0.8)
                {
                    RCLCPP_WARN(this->get_logger(), "CONFIRMED HUMAN: %f confidence", detection.conf);
                    
                    // Add your stop logic here
                    geometry_msgs::msg::Twist stop_msg;
                    stop_msg.linear.x = 0.0;
                    stop_msg.angular.z = 0.0;
                    controller_pub_->publish(stop_msg);
                }
                else if (detection.class_name == "person")
                {
                    RCLCPP_INFO(this->get_logger(), "Possible human detected, but confidence too low: %f", detection.conf);
                    // add cmd/vel to go closer to the object to get a better view and increase confidence
                    geometry_msgs::msg::Twist approach_msg;
                    approach_msg.linear.x = 0.2; // move forward slowly
                    approach_msg.angular.z = 0.0; // no turning
                    controller_pub_->publish(approach_msg);
                }
            }
        }
    }

    //rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr laser_subscriber_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr controller_pub_;
    rclcpp::Subscription<yolov8_msgs::msg::Yolov8Inference>::SharedPtr yolo_subscriber_;

};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<MyCustomNode>(); // MODIFY NAME
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}


// subsribe to the yolo detections topic
// 