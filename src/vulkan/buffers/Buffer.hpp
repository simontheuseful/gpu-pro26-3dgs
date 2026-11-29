// This file stores the common methods used to set up all buffers 
#pragma once 

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"

namespace Buffer
{
    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(vk::DeviceSize size,
                                                                     vk::BufferUsageFlags usage,
                                                                     vk::MemoryPropertyFlags properties,
                                                                     Device const& device);
}