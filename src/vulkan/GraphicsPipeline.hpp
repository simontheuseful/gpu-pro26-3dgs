#pragma once 

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/DescriptorSetLayout.hpp"
#include "vulkan/utils/ShaderUtils.hpp"

class GraphicsPipeline
{
    public:
        
        vk::raii::PipelineLayout const& getPipelineLayout() const { return pipelineLayout; }
        vk::raii::Pipeline const& getGraphicsPipeline() const {return  graphicsPipeline;}

        // colorFormat: format of the image the pipeline renders into (the offscreen image, not the swapchain)
        void create(Device const& device, vk::Format colorFormat, DescriptorSetLayout const& descriptorSetLayout);

    private:
        vk::raii::PipelineLayout pipelineLayout = nullptr;
        vk::raii::Pipeline graphicsPipeline = nullptr;

};