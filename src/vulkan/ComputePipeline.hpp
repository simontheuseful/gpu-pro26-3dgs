#pragma once

#include "VulkanInclude.hpp"
#include "vulkan/utils/ShaderUtils.hpp"
#include "vulkan/DescriptorSetLayout.hpp"
#include "vulkan/Device.hpp"

class ComputePipeline
{
public:
    vk::raii::PipelineLayout const& getComputePipelineLayout() const { return compPipelineLayout; }
    vk::raii::Pipeline const& getComputePipeline() const { return  compPipeline; }

    void create(Device const& device, DescriptorSetLayout const& descriptorSetLayout){
        vk::raii::ShaderModule shaderModeule = ShaderUtils::createShaderModule(ShaderUtils::readFile(SHADER_DIR "computeShader.spv"), device);

        vk::PipelineShaderStageCreateInfo compShaderStageInfo = {
            .stage = vk::ShaderStageFlagBits::eCompute,
            .module = shaderModeule, 
            .pName = "main",
        };

        vk::PipelineLayoutCreateInfo compPipelineLayoutInfo{
            .setLayoutCount = 1,
            .pSetLayouts = &*descriptorSetLayout.getDescriptorSetLayout(),
            .pushConstantRangeCount = 0,
            .pPushConstantRanges = nullptr,
        };

        compPipelineLayout = vk::raii::PipelineLayout(device.getLogical(), compPipelineLayoutInfo);

        vk::ComputePipelineCreateInfo compPipelineInfo = {
            .stage = compShaderStageInfo, 
            .layout = *compPipelineLayout,
        };

        compPipeline = vk::raii::Pipeline(device.getLogical(), nullptr, compPipelineInfo);
    };
private:
        vk::raii::PipelineLayout compPipelineLayout = nullptr;
        vk::raii::Pipeline compPipeline = nullptr;
};
