#pragma once
#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/buffers/GpuTypes.hpp"

class GaussianBuffer
{
public:
    void createGaussianBuffer(
        const std::vector<GaussianData>& gaussians,
        vk::raii::CommandPool const& commandPool,
        Device const& device);

    vk::raii::Buffer const& getBuffer() const { return buffer; }
    vk::DeviceSize getSize() const { return size; }

private:
    vk::raii::Buffer buffer = nullptr;
    vk::raii::DeviceMemory memory = nullptr;
    vk::DeviceSize size = 0;
};