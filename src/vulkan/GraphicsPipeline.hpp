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

        void create(Device const& device, SwapChain const& swapChain, DescriptorSetLayout const& descriptorSetLayout);

    private:
        vk::raii::PipelineLayout pipelineLayout = nullptr;
        vk::raii::Pipeline graphicsPipeline = nullptr;

};