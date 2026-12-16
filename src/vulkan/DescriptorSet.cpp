#include "vulkan/DescriptorSet.hpp"

void DescriptorSet::create(uint8_t MAX_FRAMES_IN_FLIGHT,
                           DescriptorSetLayout const& layout, 
                           DescriptorPool const& descriptorPool,
                           Device const& device,
                           UniformBuffer const& uniformBuffer,
                           GaussianBuffer const& gaussianBuffer,
                           RenderTarget const& offscreenImage)
{
    // this vector holds MAX_FRAMES_IN_FLIGHT copies of the layout 
    std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, layout.getDescriptorSetLayout());
    vk::DescriptorSetAllocateInfo       allocInfo{
        .descriptorPool = descriptorPool.getDescriptorPool(),
        .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
        .pSetLayouts = layouts.data(),
    };

    // descriptor sets are allocated but not configured
    descriptorSets = device.getLogical().allocateDescriptorSets(allocInfo);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        vk::DescriptorBufferInfo uniformBufferInfo
        {
            .buffer = uniformBuffer.getUniformBuffers()[i],
            .offset = 0,
            // vk::WholeSize can also be used for overwritting the whole buffer
            .range = uniformBuffer.getSizeUniformBufferObject(), 
        };

        vk::DescriptorBufferInfo gaussianBufferInfo
        {
            .buffer = gaussianBuffer.getBuffer(),
            .offset = 0,
            .range = gaussianBuffer.getSize(),
        };

        vk::DescriptorImageInfo offscreenImageInfo
        {
            .imageView = offscreenImage.getOffscreenImageViews()[i],
            .imageLayout = vk::ImageLayout::eGeneral,
        };

        std::array descriptorWrites = {
            vk::WriteDescriptorSet {
                .dstSet = descriptorSets[i], // specify to update the descriptor set
                .dstBinding = 0, 
                .dstArrayElement = 0, 
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer, 
                .pBufferInfo = &uniformBufferInfo, 
            },
            vk::WriteDescriptorSet {
                .dstSet = descriptorSets[i],
                .dstBinding = 1,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .pBufferInfo = &gaussianBufferInfo,
            },
            vk::WriteDescriptorSet{
                .dstSet = descriptorSets[i],
                .dstBinding = 2,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eStorageImage,
                .pImageInfo = &offscreenImageInfo,
            }
        };


        device.getLogical().updateDescriptorSets(descriptorWrites, {});
    }


}