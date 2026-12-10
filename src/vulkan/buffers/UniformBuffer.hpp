#pragma once 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <chrono>

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/buffers/Buffer.hpp"
#include "vulkan/Device.hpp"


// TODO : this is still not set for multiple buffers 
// maybe this class has to be a template e.g. UniformBuffer<StorageBuffer> ... to create multiple Uniform Buffers
class UniformBuffer
{
public:
    std::vector<vk::raii::Buffer> const& getUniformBuffers() const { return uniformBuffers; };
    // pass the value (and not the reference), as sizeof produces a temporary value
    size_t getSizeUniformBufferObject() const { return sizeof(UniformBufferObject); };

    void create(uint8_t const MAX_FRAMES_IN_FLIGHT,Device const& device);
    void updateUniformBuffer(Camera& camera, uint32_t currentImage, SwapChain const& swapChain);

private:
    // uniforms require alignment!!
    // Scalars have to be aligned by N (= 4 bytes given 32-bit floats).
    // A float2 must be aligned by 2N (= 8 bytes)
    // A float3 or float4 must be aligned by 4N (= 16 bytes)

    struct UniformBufferObject
    {
        alignas(16) glm::mat4 model;
        alignas(16) glm::mat4 view;
        alignas(16) glm::mat4 proj;
    };

    std::vector<vk::raii::Buffer>       uniformBuffers; // handle with size and type e.g. eUniformBuffer
    std::vector<vk::raii::DeviceMemory> uniformBuffersMemory; // actual memory allocation on the GPU
    std::vector<void *>                 uniformBuffersMapped; // a CPU pointer to the allocaion on the GPU
};
