#include "vulkan/buffers/UniformBuffer.hpp"

void UniformBuffer::create(uint8_t const MAX_FRAMES_IN_FLIGHT, Device const& device)
{
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        vk::DeviceSize bufferSize = sizeof(CameraUBO);

        auto [buffer, bufferMem]  = Buffer::createBuffer(
            bufferSize, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent, 
            device);

        uniformBuffers.emplace_back(std::move(buffer));
        uniformBuffersMemory.emplace_back(std::move(bufferMem));
        uniformBuffersMapped.emplace_back( uniformBuffersMemory.back().mapMemory(0, bufferSize));
    }
}


// this should later go in a Camera class 
void UniformBuffer::updateUniformBuffer(Camera& camera, uint32_t currentImage, SwapChain const& swapChain)
{
    // Camera Uniform Object
    CameraUBO ubo{};
    ubo.model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -2.0f)); // transformation for the scene object (now only the triangle)
    ubo.view  = camera.getViewMatrix();
    
    // aspect ratio of the window (which can be resized)
    float aspect = static_cast<float>(swapChain.getSCExtent().width)/ swapChain.getSCExtent().height;
    ubo.proj = camera.getProjectionMatrix(aspect);
    ubo.viewport = glm::vec4(static_cast<float>(swapChain.getSCExtent().width),
                             static_cast<float>(swapChain.getSCExtent().height), 0.0f, 0.0f);


    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}