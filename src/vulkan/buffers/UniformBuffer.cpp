#include "vulkan/buffers/UniformBuffer.hpp"

void UniformBuffer::create(uint8_t const MAX_FRAMES_IN_FLIGHT, Device const& device)
{
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        vk::DeviceSize bufferSize = sizeof(UniformBufferObject);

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
void UniformBuffer::updateUniformBuffer(uint32_t currentImage, SwapChain const& swapChain)
{
    static auto startTime = std::chrono::high_resolution_clock::now();

    auto currentTime = std::chrono::high_resolution_clock::now();
    float time       = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

    UniformBufferObject ubo{};
    ubo.model = rotate(glm::mat4(1.0), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    // look at the geometry from a 45 degree angle (later change, this was from the tutorial)
    ubo.view  = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    
    // aspect ratio of the window (which can be resized)
    float aspect = static_cast<float>(swapChain.getSCExtent().width)/ swapChain.getSCExtent().height;
    // evaluated in compile time 
    constexpr float nearPlane = 0.1f;
    constexpr float farPlane = 10.0f;
    // perspective projection of 45 degrees
    ubo.proj = glm::perspective(glm::radians(45.0f), aspect , nearPlane, farPlane); 

    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));

}