#pragma once 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/buffers/Buffer.hpp"
#include "vulkan/Device.hpp"

#include "vulkan/buffers/GpuTypes.hpp"

// TODO : this is still not set for multiple buffers 
// maybe this class has to be a template e.g. UniformBuffer<StorageBuffer> ... to create multiple Uniform Buffers
class UniformBuffer
{
public:
    std::vector<vk::raii::Buffer> const& getUniformBuffers() const { return uniformBuffers; };
    // pass the value (and not the reference), as sizeof produces a temporary value
    size_t getSizeUniformBufferObject() const { return sizeof(CameraUBO); };

    void create(uint8_t const MAX_FRAMES_IN_FLIGHT,Device const& device);
    void updateUniformBuffer(Camera& camera, uint32_t currentImage, SwapChain const& swapChain);

private:

    std::vector<vk::raii::Buffer>       uniformBuffers; // handle with size and type e.g. eUniformBuffer
    std::vector<vk::raii::DeviceMemory> uniformBuffersMemory; // actual memory allocation on the GPU
    std::vector<void *>                 uniformBuffersMapped; // a CPU pointer to the allocaion on the GPU
};
