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

    // VRAM memory
    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createDeviceLocalBuffer(
        void const* data, vk::DeviceSize size, vk::BufferUsageFlags usage,
        vk::raii::CommandPool const& pool, vk::raii::Queue const& queue, Device const& device)
    {
        // staging buffer(source):
        // we first need a buffer the CPU can write to (memcpy)
        auto [stagingBuffer, stagingMemory] = createBuffer(size, vk::BufferUsageFlagBits::eTransferSrc,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, device);

        void* mapped = stagingMemory.mapMemory(0, size);
        std::memcpy(mapped, data, size);
        stagingMemory.unmapMemory(); // invalidates the pointer given by .mapMemory()

        // device local buffer (destination)
        // CPU can't write to it directly; GPU copies it to its VRAM for faster access
        // We add eTransferDst to the usage flag, so that the GPU can copy from it, whilst also keeping its original purpose
        auto [buffer, memory] = createBuffer(size, usage | vk::BufferUsageFlagBits::eTransferDst,
            vk::MemoryPropertyFlagBits::eDeviceLocal, device);

        // copying src to GPU VRAM
        copyBuffer(stagingBuffer, buffer, size, pool, queue, device);

        return { std::move(buffer), std::move(memory) };
    }

    void copyBuffer(vk::raii::Buffer const& src,
        vk::raii::Buffer const& dst,
        vk::DeviceSize size,
        vk::raii::CommandPool const& pool,
        vk::raii::Queue const& queue,
        Device const& device)
    {
        vk::CommandBufferAllocateInfo allocInfo{ .commandPool = *pool,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = 1 };

        vk::raii::CommandBuffer cmd = std::move(vk::raii::CommandBuffers(device.getLogical(), allocInfo).front());

        cmd.begin({ .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
        // when reading this command buffer, the GPU will copy 'size' bytes of memory from the 
        // address at src (RAM) to dst address (VRAM) via the PCIe
        // fyi, the tracking of allocated VRAM pages happens in the OS, which is why we create the dst-handle on the CPU side, if that makes sense(?)
        cmd.copyBuffer(*src, *dst, vk::BufferCopy{ .srcOffset = 0, .dstOffset = 0, .size = size });
        cmd.end();

        vk::SubmitInfo submitInfo{ .commandBufferCount = 1, .pCommandBuffers = &*cmd };
        queue.submit(submitInfo, nullptr);
        queue.waitIdle(); // TOOD: replace with a fence
    }

}

