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

    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createDeviceLocalBuffer(
        void const* data, vk::DeviceSize size, vk::BufferUsageFlags usage,
        vk::raii::CommandPool const& pool, vk::raii::Queue const& queue, Device const& device);

    void copyBuffer(vk::raii::Buffer const& src,
                    vk::raii::Buffer const& dst,
                    vk::DeviceSize size,
                    vk::raii::CommandPool const& pool,
                    vk::raii::Queue const& queue,
                    Device const& device);
}