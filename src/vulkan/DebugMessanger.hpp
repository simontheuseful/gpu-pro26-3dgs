#pragma once
#include <iostream>

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Instance.hpp"

class DebugMessanger
{
public:
    void create(Instance const& instance);
	vk::raii::DebugUtilsMessengerEXT const& getDebugMessenger() const {return debugMessenger;} ;

private:
	vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
};
