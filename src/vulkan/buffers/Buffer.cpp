#include "vulkan/buffers/Buffer.hpp"

// private function that only will be visible in this file 
static uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties, Device const& device)
{
    vk::PhysicalDeviceMemoryProperties memProperties = device.getPhysical().getMemoryProperties();

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
    {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
        {
            return i;
        }
    }

    throw std::runtime_error("failed to find suitable memory type!");
}

namespace Buffer
{
    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(vk::DeviceSize size,
                                                                     vk::BufferUsageFlags usage,    
                                                                     vk::MemoryPropertyFlags properties,
                                                                     Device const& device)
    {
        vk::BufferCreateInfo   bufferInfo{.size = size, .usage = usage, .sharingMode = vk::SharingMode::eExclusive};
        vk::raii::Buffer       buffer          = vk::raii::Buffer(device.getLogical(), bufferInfo);
        vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();
        vk::MemoryAllocateInfo allocInfo{.allocationSize = memRequirements.size, .memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties, device)};
        vk::raii::DeviceMemory bufferMemory = vk::raii::DeviceMemory(device.getLogical(), allocInfo);
        buffer.bindMemory(*bufferMemory, 0);
        return {std::move(buffer), std::move(bufferMemory)};
    }

}

