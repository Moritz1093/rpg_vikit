/*
 * ros_params_helper.h
 *
 *  Created on: Feb 22, 2013
 *      Author: cforster
 *
 * from libpointmatcher_ros
 *
 * ROS2 version: parameters belong to a node. Names may still be given in
 * ROS1 style ("ns/param"); a leading '/' is dropped and '/' becomes '.'.
 * Parameters that are not declared yet are declared on first access, so a
 * value from the node's parameter file is picked up.
 */

#ifndef ROS_PARAMS_HELPER_H_
#define ROS_PARAMS_HELPER_H_

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>
#include <rclcpp/rclcpp.hpp>

namespace vk {
namespace params_detail {

inline std::string toParamName(const std::string& name)
{
  std::string n = name;
  while(!n.empty() && n[0] == '/') n.erase(0, 1);
  std::replace(n.begin(), n.end(), '/', '.');
  return n;
}

inline bool lookup(const rclcpp::Node::SharedPtr& node, const std::string& n, rclcpp::Parameter& p)
{
  if(!node->has_parameter(n))
  {
    rcl_interfaces::msg::ParameterDescriptor d;
    d.dynamic_typing = true;
    node->declare_parameter(n, rclcpp::ParameterValue(), d);
  }
  return node->get_parameter(n, p) && p.get_type() != rclcpp::ParameterType::PARAMETER_NOT_SET;
}

template<typename T>
bool convert(const rclcpp::Parameter& p, T& v)
{
  try { v = p.get_value<T>(); return true; }
  catch(const rclcpp::exceptions::InvalidParameterTypeException&) { return false; }
}

// like ros::param in ROS1: an integer value may be read as double
template<>
inline bool convert<double>(const rclcpp::Parameter& p, double& v)
{
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE) { v = p.as_double(); return true; }
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER) { v = static_cast<double>(p.as_int()); return true; }
  return false;
}

template<>
inline bool convert<int>(const rclcpp::Parameter& p, int& v)
{
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER) { v = static_cast<int>(p.as_int()); return true; }
  return false;
}

// lists: in ROS2 YAML, [1, 0, 0] is an integer array; like ros::param, accept it as double list
template<>
inline bool convert<std::vector<double>>(const rclcpp::Parameter& p, std::vector<double>& v)
{
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_DOUBLE_ARRAY) { v = p.as_double_array(); return true; }
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER_ARRAY)
  {
    const auto a = p.as_integer_array();
    v.assign(a.begin(), a.end());
    return true;
  }
  return false;
}

template<>
inline bool convert<std::vector<int>>(const rclcpp::Parameter& p, std::vector<int>& v)
{
  if(p.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER_ARRAY)
  {
    const auto a = p.as_integer_array();
    v.assign(a.begin(), a.end());
    return true;
  }
  return false;
}

// text for log messages (lists printed as [a, b, ...])
template<typename T>
std::string str(const T& v)
{
  std::ostringstream ss;
  ss << v;
  return ss.str();
}

template<typename T>
std::string str(const std::vector<T>& v)
{
  std::ostringstream ss;
  ss << "[";
  for(size_t i = 0; i < v.size(); ++i) ss << (i ? ", " : "") << v[i];
  ss << "]";
  return ss.str();
}

} // namespace params_detail

inline
bool hasParam(const rclcpp::Node::SharedPtr& node, const std::string& name)
{
  rclcpp::Parameter p;
  return params_detail::lookup(node, params_detail::toParamName(name), p);
}

template<typename T>
T getParam(const rclcpp::Node::SharedPtr& node, const std::string& name, const T& defaultValue)
{
  const std::string n = params_detail::toParamName(name);
  rclcpp::Parameter p;
  T v;
  if(params_detail::lookup(node, n, p) && params_detail::convert(p, v))
  {
    RCLCPP_INFO_STREAM(node->get_logger(), "Found parameter: " << n << ", value: " << params_detail::str(v));
    return v;
  }
  else
    RCLCPP_WARN_STREAM(node->get_logger(), "Cannot find value for parameter: " << n << ", assigning default: " << params_detail::str(defaultValue));
  return defaultValue;
}

template<typename T>
T getParam(const rclcpp::Node::SharedPtr& node, const std::string& name)
{
  const std::string n = params_detail::toParamName(name);
  rclcpp::Parameter p;
  T v;
  if(params_detail::lookup(node, n, p) && params_detail::convert(p, v))
  {
    RCLCPP_INFO_STREAM(node->get_logger(), "Found parameter: " << n << ", value: " << params_detail::str(v));
    return v;
  }
  // ROS1 version retried 5 times and then returned T(); parameters in ROS2 are
  // available at node start, so retrying does not help.
  RCLCPP_ERROR_STREAM(node->get_logger(), "Cannot find value for parameter: " << n);
  return T();
}

} // namespace vk

#endif // ROS_PARAMS_HELPER_H_
