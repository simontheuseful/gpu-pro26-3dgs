#pragma once 
#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/GraphicsPipeline.hpp"
#include "vulkan/DescriptorSet.hpp"

class CommandBuffer
{
    public: 
        vk::raii::CommandPool const& getCommandPool() const { return commandPool; }
        std::vector<vk::raii::CommandBuffer> const& getCommandBuffers() const { return commandBuffers; }
        uint32_t& getFrameIndex() { return frameIndex;}

        // these are now separated functions 
        // as commandbuffer needs to be created after the buffers (uniform, vertexbuffers, ... ) are inititalized
        void createCommandPool(Device const& device);
        void createCommandBuffer(Device const& device, uint8_t MAX_FRAMES_IN_FLIGHT);

        void recordCommandBuffer(uint32_t imageIndex, SwapChain const& swapChain,
                                GraphicsPipeline const& graphicsPipeline, DescriptorSet const& descriptorSet);

    private:   
        vk::raii::CommandPool commandPool = nullptr;
        std::vector<vk::raii::CommandBuffer> commandBuffers;
        uint32_t 			frameIndex				 = 0;
    
        void transition_image_layout(
            uint32_t                imageIndex,
            vk::ImageLayout         old_layout,
            vk::ImageLayout         new_layout,
            vk::AccessFlags2        src_access_mask,
            vk::AccessFlags2        dst_access_mask,
            vk::PipelineStageFlags2 src_stage_mask,
            vk::PipelineStageFlags2 dst_stage_mask,
            SwapChain const& swapChain);
};