#include "vulkan/DescriptorSetLayout.hpp"



void DescriptorSetLayout::create(Device const& device)
{

    // this allows to store multiple Layouts for the same set
    bindings = 
    { 
        vk::DescriptorSetLayoutBinding {
            // binding is the slot inside this Set 
            // this means that different Sets can have repeating binding Numbers!
            .binding = 0, // slot number that has to match the shader 
            .descriptorType = vk::DescriptorType::eUniformBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eCompute
        },
        vk::DescriptorSetLayoutBinding {
            .binding = 1,
            .descriptorType = vk::DescriptorType::eStorageBuffer,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute 
        },
        // for the image output of the compute shader to write on 
        vk::DescriptorSetLayoutBinding{
            .binding = 2,
            .descriptorType = vk::DescriptorType::eStorageImage,
            .descriptorCount = 1,
            .stageFlags = vk::ShaderStageFlagBits::eCompute,
        },

    };

    vk::DescriptorSetLayoutCreateInfo layoutInfo{
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings = bindings.data(),
    };

    descriptorSetLayout = vk::raii::DescriptorSetLayout(device.getLogical(), layoutInfo);
}