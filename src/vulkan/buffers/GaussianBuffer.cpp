#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/buffers/Buffer.hpp"

void GaussianBuffer::createGaussianBuffer(
    const std::vector<GaussianData>& gaussians,
    vk::raii::CommandPool const& commandPool,
    Device const& device) 
{
    std::vector<glm::vec4> positions;
    positions.reserve(gaussians.size());

    for (const GaussianData& gaussian : gaussians) {
        positions.push_back(gaussian.position);
    }

    const vk::DeviceSize size = positions.size() * sizeof(glm::vec4);

    auto [newBuffer, newMemory] = Buffer::createDeviceLocalBuffer(
        positions.data(),
        size,
        vk::BufferUsageFlagBits::eStorageBuffer,
        commandPool,
        device.getQueue(),
        device);

    buffer = std::move(newBuffer);
    memory = std::move(newMemory);
}

