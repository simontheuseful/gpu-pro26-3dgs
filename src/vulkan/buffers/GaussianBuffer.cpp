#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/buffers/Buffer.hpp"


void GaussianBuffer::createGaussianBuffer(
    const std::vector<GaussianData>& gaussians,
    vk::raii::CommandPool const& commandPool,
    Device const& device) 
{
    const vk::DeviceSize gaussianSize = gaussians.size() * sizeof(GaussianData);

    auto [newBuffer, newMemory] = Buffer::createDeviceLocalBuffer(
        gaussians.data(),
        gaussianSize,
        vk::BufferUsageFlagBits::eStorageBuffer,
        commandPool,
        device.getQueue(),
        device);

    size = gaussianSize;
    buffer = std::move(newBuffer);
    memory = std::move(newMemory);
}

