#include "vulkan/DescriptorSet.hpp"

void DescriptorSet::create(uint8_t MAX_FRAMES_IN_FLIGHT,
                           DescriptorSetLayout const& layout, 
                           DescriptorPool const& descriptorPool,
                           Device const& device,
                           UniformBuffer const& uniformBuffer,
                           GaussianBuffer const& gaussianBuffer)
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
        // this must be extended when more buffers are added
        vk::DescriptorBufferInfo bufferInfo
        {
            .buffer = uniformBuffer.getUniformBuffers()[i],
            .offset = 0,
            // vk::WholeSize can also be used for overwritting the whole buffer
            .range = uniformBuffer.getSizeUniformBufferObject(), 
        };

        // the gaussian buffer is read-only during rendering, so all frames share the same buffer
        vk::DescriptorBufferInfo gaussianBufferInfo
        {
            .buffer = gaussianBuffer.getBuffer(),
            .offset = 0,
            .range = gaussianBuffer.getSize(),
        };

        std::array descriptorWrites = {
            vk::WriteDescriptorSet {
                .dstSet = descriptorSets[i], // specify to update the descriptor set
                .dstBinding = 0, // this must change according to the uniform binding
                .dstArrayElement = 0, 
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer, // this must be change for every different type
                .pBufferInfo = &bufferInfo, // change this to the corresponding bufferInfo
            },

            vk::WriteDescriptorSet {
                .dstSet = descriptorSets[i],
                .dstBinding = 1,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eStorageBuffer,
                .pBufferInfo = &gaussianBufferInfo,
            },
        };


        device.getLogical().updateDescriptorSets(descriptorWrites, {});
    }


}