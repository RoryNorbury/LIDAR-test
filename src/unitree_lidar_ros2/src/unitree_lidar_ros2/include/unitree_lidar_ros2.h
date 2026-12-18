/**********************************************************************
 Copyright (c) 2020-2024, Unitree Robotics.Co.Ltd. All rights reserved.
***********************************************************************/

#pragma once

#define BOOST_BIND_NO_PLACEHOLDERS

#include <memory>
#include "iostream"
#include <string>
#include <stdio.h>
#include <iterator>
#include <algorithm>
#include <chrono>
#include <thread>

#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>
#include <pcl_conversions/pcl_conversions.h>

#include "sensor_msgs/msg/point_cloud2.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "std_msgs/msg/header.hpp"

#include "rclcpp/rclcpp.hpp"
#include "rclcpp/time.hpp"

#include "rclcpp_lifecycle/lifecycle_node.hpp"

#include "tf2_ros/transform_broadcaster.h"
#include "tf2/LinearMath/Quaternion.h"
#include "geometry_msgs/msg/transform_stamped.hpp"

// SDK
#include "unitree_lidar_sdk_pcl.h"


using std::placeholders::_1;

class UnitreeLidarSDKNode : public rclcpp_lifecycle::LifecycleNode
{
public:
    explicit UnitreeLidarSDKNode(const rclcpp::NodeOptions &options = rclcpp::NodeOptions());

    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_configure(const rclcpp_lifecycle::State &);

    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_activate(const rclcpp_lifecycle::State &);
    
    rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
    on_deactivate(const rclcpp_lifecycle::State &);

    ~UnitreeLidarSDKNode() {};

    void timer_callback();

protected:
    // ROS
    rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr pub_cloud_;
    rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr pub_imu_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::shared_ptr<tf2_ros::TransformBroadcaster> broadcaster_;

    // Unitree Lidar Reader
    UnitreeLidarReader *lsdk_;

    // Config params
    int work_mode_;
    int initialize_type_;
    int local_port_;
    std::string local_ip_;
    int lidar_port_;
    std::string lidar_ip_;
    std::string serial_port_;
    int baudrate_;
    
    int cloud_scan_num_;
    bool use_system_timestamp_;
    double range_min_;
    double range_max_;

    std::string cloud_frame_;
    std::string cloud_topic_;

    std::string imu_frame_;
    std::string imu_topic_;
};

///////////////////////////////////////////////////////////////////

UnitreeLidarSDKNode::UnitreeLidarSDKNode(const rclcpp::NodeOptions &options)
    : rclcpp_lifecycle::LifecycleNode("unitre_lidar_sdk_node", options)
{
}

void UnitreeLidarSDKNode::timer_callback()
{
    int result = lsdk_->runParse();
    static pcl::PointCloud<PointType>::Ptr cloudOut(new pcl::PointCloud<PointType>());

    // RCLCPP_INFO(this->get_logger(), "result = %d", result);

    if (result == LIDAR_IMU_DATA_PACKET_TYPE)
    {
        LidarImuData imu;
        lsdk_->getImuData(imu);

        if (lsdk_->getImuData(imu))
        {
            // publish imu message
            rclcpp::Time timestamp(imu.info.stamp.sec, imu.info.stamp.nsec);

            sensor_msgs::msg::Imu imuMsg;
            imuMsg.header.frame_id = imu_frame_;
            imuMsg.header.stamp = timestamp;

            imuMsg.orientation.x = imu.quaternion[0];
            imuMsg.orientation.y = imu.quaternion[1];
            imuMsg.orientation.z = imu.quaternion[2];
            imuMsg.orientation.w = imu.quaternion[3];

            imuMsg.angular_velocity.x = imu.angular_velocity[0];
            imuMsg.angular_velocity.y = imu.angular_velocity[1];
            imuMsg.angular_velocity.z = imu.angular_velocity[2];

            imuMsg.linear_acceleration.x = imu.linear_acceleration[0];
            imuMsg.linear_acceleration.y = imu.linear_acceleration[1];
            imuMsg.linear_acceleration.z = imu.linear_acceleration[2];

            pub_imu_->publish(imuMsg);

            // publish tf from initial imu to real-time imu
            geometry_msgs::msg::TransformStamped transformStamped;
            transformStamped.header.stamp = this->now(); // 使用当前时间
            transformStamped.header.frame_id = imu_frame_ + "_initial"; // 父坐标系
            transformStamped.child_frame_id = imu_frame_; // 子坐标系
            transformStamped.transform.translation.x = 0;
            transformStamped.transform.translation.y = 0;
            transformStamped.transform.translation.z = 0;
            transformStamped.transform.rotation.x = imu.quaternion[1];
            transformStamped.transform.rotation.y = imu.quaternion[2];
            transformStamped.transform.rotation.z = imu.quaternion[3];
            transformStamped.transform.rotation.w = imu.quaternion[0];
            broadcaster_->sendTransform(transformStamped);

            // publish tf from imu to lidar
            transformStamped.header.frame_id = imu_frame_; // 父坐标系
            transformStamped.child_frame_id = cloud_frame_; // 子坐标系
            transformStamped.transform.translation.x = 0.007698;
            transformStamped.transform.translation.y = 0.014655;
            transformStamped.transform.translation.z = -0.00667;
            transformStamped.transform.rotation.x = 0;
            transformStamped.transform.rotation.y = 0;
            transformStamped.transform.rotation.z = 0;
            transformStamped.transform.rotation.w = 1;
            broadcaster_->sendTransform(transformStamped);
        }
    }
    else if (result == LIDAR_POINT_DATA_PACKET_TYPE)
    {
        // RCLCPP_INFO(this->get_logger(), "POINT_CLOUD");
        PointCloudUnitree cloud;
        if (lsdk_->getPointCloud(cloud))
        {
            transformUnitreeCloudToPCL(cloud, cloudOut);

            rclcpp::Time timestamp(
                static_cast<int32_t>(cloud.stamp),
                static_cast<uint32_t>((cloud.stamp - static_cast<int32_t>(cloud.stamp)) * 1e9));

            sensor_msgs::msg::PointCloud2 cloud_msg;
            pcl::toROSMsg(*cloudOut, cloud_msg);
            cloud_msg.header.frame_id = cloud_frame_;
            cloud_msg.header.stamp = timestamp;

            pub_cloud_->publish(cloud_msg);
        }
    }
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
UnitreeLidarSDKNode::on_configure(const rclcpp_lifecycle::State &)
{
    RCLCPP_INFO(this->get_logger(), "Configuring Unitree Lidar SDK Node");

    // load config parameters
    this->declare_parameter<int>("initialize_type", 2);
    this->declare_parameter<int>("work_mode", 0);
    this->declare_parameter<bool>("use_system_timestamp", true);
    this->declare_parameter<double>("range_min", 0);
    this->declare_parameter<double>("range_max", 50);
    this->declare_parameter<int>("cloud_scan_num", 18);

    this->declare_parameter<std::string>("serial_port", "/dev/ttyACM0");
    this->declare_parameter<int>("baudrate", 4000000);

    this->declare_parameter<int>("lidar_port", 6101);
    this->declare_parameter<std::string>("lidar_ip", "192.168.1.2");
    this->declare_parameter<int>("local_port", 6201);
    this->declare_parameter<std::string>("local_ip", "192.168.1.62");

    this->declare_parameter<std::string>("cloud_frame", "unilidar_lidar");
    this->declare_parameter<std::string>("cloud_topic", "unilidar/cloud");

    this->declare_parameter<std::string>("imu_frame", "unilidar_imu");
    this->declare_parameter<std::string>("imu_topic", "unilidar/imu");

    work_mode_ = this->get_parameter("work_mode").as_int();
    initialize_type_ = this->get_parameter("initialize_type").as_int();

    serial_port_ = this->get_parameter("serial_port").as_string();
    baudrate_ = this->get_parameter("baudrate").as_int();

    lidar_port_ = this->get_parameter("lidar_port").as_int();
    lidar_ip_ = this->get_parameter("lidar_ip").as_string();
    local_port_ = this->get_parameter("local_port").as_int();
    local_ip_ = this->get_parameter("local_ip").as_string();

    cloud_scan_num_ = this->get_parameter("cloud_scan_num").as_int();
    use_system_timestamp_ = this->get_parameter("use_system_timestamp").as_bool();
    range_max_ = this->get_parameter("range_max").as_double();
    range_min_ = this->get_parameter("range_min").as_double();

    cloud_frame_ = this->get_parameter("cloud_frame").as_string();
    cloud_topic_ = this->get_parameter("cloud_topic").as_string();

    imu_frame_ = this->get_parameter("imu_frame").as_string();
    imu_topic_ = this->get_parameter("imu_topic").as_string();

    // Initialize UnitreeLidarReader
    lsdk_ = createUnitreeLidarReader();

    RCLCPP_INFO(this->get_logger(), "initialize_type_ = %d", initialize_type_);

    if (initialize_type_ == 1)
    {
        lsdk_->initializeSerial(serial_port_, baudrate_,
                                cloud_scan_num_, use_system_timestamp_, range_min_, range_max_);
    }
    else if (initialize_type_ == 2)
    {
        lsdk_->initializeUDP(lidar_port_, lidar_ip_, local_port_, local_ip_,
                            cloud_scan_num_, use_system_timestamp_, range_min_, range_max_);
    }
    else
    {
        RCLCPP_ERROR(this->get_logger(), "initialize_type is not right! exit now ...");
        exit(0);
    }

    lsdk_->setLidarWorkMode(work_mode_);
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    lsdk_->resetLidar();
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    
    // Get lidar version
    // Added by SRT - Ensures that the Lidar is ready to send data before proceeding
    
    RCLCPP_INFO(this->get_logger(), "Waiting for Lidar to be ready...");
    std::string versionSDK;
    std::string versionHardware;
    std::string versionFirmware;
    while (!lsdk_->getVersionOfLidarFirmware(versionFirmware))
    {
        lsdk_->runParse();
    }
    lsdk_->getVersionOfLidarHardware(versionHardware);
    lsdk_->getVersionOfSDK(versionSDK);



    RCLCPP_INFO(this->get_logger(), "lidar hardware version = %s", versionHardware.c_str());
    RCLCPP_INFO(this->get_logger(), "lidar firmware version = %s", versionFirmware.c_str());
    RCLCPP_INFO(this->get_logger(), "lidar sdk version = %s", versionSDK.c_str());

    float dirtyPercentage;
    while(!lsdk_->getDirtyPercentage(dirtyPercentage)){
        lsdk_->runParse();
    }
    RCLCPP_INFO(this->get_logger(), "dirty percentage = %.2f", dirtyPercentage);

    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    // ROS2
    broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(*this);
    pub_cloud_ = this->create_publisher<sensor_msgs::msg::PointCloud2>(cloud_topic_, 10);
    pub_imu_ = this->create_publisher<sensor_msgs::msg::Imu>(imu_topic_, 10);
    timer_ = this->create_wall_timer(std::chrono::milliseconds(1), std::bind(&UnitreeLidarSDKNode::timer_callback, this));

    // Stop timer while node is inactive
    timer_->cancel();

    return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
UnitreeLidarSDKNode::on_activate(const rclcpp_lifecycle::State &)
{
    RCLCPP_INFO(this->get_logger(), "Activating Unitree Lidar SDK Node");

    timer_->reset();

    return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
}

rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn
UnitreeLidarSDKNode::on_deactivate(const rclcpp_lifecycle::State &)
{
    RCLCPP_INFO(this->get_logger(), "Deactivating Unitree Lidar SDK Node");
    lsdk_->stopLidarRotation();
    timer_->cancel();

    return rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn::SUCCESS;
}