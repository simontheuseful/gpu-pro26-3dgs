#pragma once

#include "VulkanInclude.hpp"
#include "vulkan/utils/ShaderUtils.hpp"
#include "vulkan/Device.hpp"

class ComputePipeline
{
public:

    //void create(Device const& device){
    //    vk::raii::ShaderModule shaderModeule = ShaderUtils::createShaderModule(ShaderUtils::readFile(SHADER_DIR "computeShader.spv"), device);

    //    vk::PipelineShaderStageCreateInfo computeShaderStageInfo = {
    //        .stage = vk::ShaderStageFlagBits::eCompute,
    //        .module = shaderModeule, 
    //        .pName = "compMain",
    //    };

    //    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
    //        .setLayoutCount = 1,
    //        //.pSetLayouts = &*computeDescriptorSetLayout, // TODO : Descriptor Layout to be implemented 
    //    };
    //    computePipelineLayout = vk::raii::PipelineLayout(device.getLogical(), pipelineLayoutInfo);
    //    vk::ComputePipelineCreateInfo pipelineInfo = {
    //        .stage = computeShaderStageInfo, 
    //        .layout = *computePipelineLayout,
    //    };
    //    computePipeline = vk::raii::Pipeline(device.getLogical(), nullptr, pipelineInfo);
    //};
private:
        vk::raii::PipelineLayout computePipelineLayout = nullptr;
        vk::raii::Pipeline computePipeline = nullptr;
};
