#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/buffers/Buffer.hpp"

#include <stdexcept>

void GaussianBuffer::createGaussianBuffer(
    const std::vector<GaussianData>& gaussians,
    vk::raii::CommandPool const& commandPool,
    Device const& device)
{
    if (gaussians.empty())
        throw std::runtime_error("GaussianBuffer: no gaussians to upload");

    // GaussianData only contains vec4s, so the C++ layout matches std430 in the shader (352 bytes each)
    const vk::DeviceSize gaussianSize = gaussians.size() * sizeof(GaussianData);

    auto [newBuffer, newMemory] = Buffer::createDeviceLocalBuffer(
        gaussians.data(),
        gaussianSize,
        vk::BufferUsageFlagBits::eStorageBuffer,
        commandPool,
        device.getQueue(),
        device);

    size = gaussianSize;
    count = static_cast<uint32_t>(gaussians.size());
    buffer = std::move(newBuffer);
    memory = std::move(newMemory);
}
