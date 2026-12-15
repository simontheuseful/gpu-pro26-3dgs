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
        vk::raii::CommandBuffer const& getCommandBuffer() const { return commandBuffer; }
        uint32_t& getFrameIndex() { return frameIndex;}

        // these are now separated functions 
        // as commandbuffer needs to be created after the buffers (uniform, vertexbuffers, ... ) are inititalized
        void createCommandPool(Device const& device);
        void createCommandBuffer(Device const& device);

        void recordCommandBuffer(uint32_t imageIndex, SwapChain const& swapChain,
                                GraphicsPipeline const& graphicsPipeline, DescriptorSet const& descriptorSet,
                                uint32_t gaussianCount);

    private:   
        vk::raii::CommandPool commandPool = nullptr;
        vk::raii::CommandBuffer commandBuffer = nullptr;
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