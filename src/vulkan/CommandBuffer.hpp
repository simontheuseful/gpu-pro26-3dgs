#pragma once 
#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/RenderTarget.hpp"
#include "vulkan/GraphicsPipeline.hpp"
#include "vulkan/ComputePipeline.hpp"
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

        // records: [graphics OR compute pass] -> blit offscreen image to swapchain
        void recordCommandBuffer(uint32_t imageIndex,
                                SwapChain const& swapChain,
                                RenderTarget const& renderTarget,
                                bool computePipelineActive,
                                GraphicsPipeline const& graphicsPipeline,
                                ComputePipeline const& computePipeline,
                                DescriptorSet const& descriptorSet);

    private:
        vk::raii::CommandPool commandPool = nullptr;
        std::vector<vk::raii::CommandBuffer> commandBuffers;
        uint32_t 			frameIndex				 = 0;

        // each pass renders into the offscreen image of this frame and leaves it in eTransferSrcOptimal
        void recordGraphicsPass(RenderTarget const& renderTarget,
                                GraphicsPipeline const& graphicsPipeline,
                                DescriptorSet const& descriptorSet);
        void recordComputePass(RenderTarget const& renderTarget,
                               ComputePipeline const& computePipeline,
                               DescriptorSet const& descriptorSet);
        // copies the offscreen image into the swapchain image and prepares it for presentation
        void recordBlitToSwapchain(uint32_t imageIndex,
                                   SwapChain const& swapChain,
                                   RenderTarget const& renderTarget);

        void transition_image_layout(
            vk::ImageLayout         old_layout,
            vk::ImageLayout         new_layout,
            vk::AccessFlags2        src_access_mask,
            vk::AccessFlags2        dst_access_mask,
            vk::PipelineStageFlags2 src_stage_mask,
            vk::PipelineStageFlags2 dst_stage_mask,
            vk::Image image);
};