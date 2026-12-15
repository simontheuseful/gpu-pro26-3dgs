#pragma once
#include <vector>

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/buffers/GpuTypes.hpp"

// Device-local storage buffer holding the full GaussianData array.
// The vertex shader reads one GaussianData per instance (SV_InstanceID).
class GaussianBuffer
{
public:
    void createGaussianBuffer(
        const std::vector<GaussianData>& gaussians,
        vk::raii::CommandPool const& commandPool,
        Device const& device);

    vk::raii::Buffer const& getBuffer() const { return buffer; }
    vk::DeviceSize getSize() const { return size; }
    uint32_t getCount() const { return count; }

private:
    vk::raii::Buffer buffer = nullptr;
    vk::raii::DeviceMemory memory = nullptr;
    vk::DeviceSize size = 0;
    uint32_t count = 0;
};
