#include "vulkan/DescriptorPool.hpp"

void DescriptorPool::create(uint8_t MAX_FRAMES_IN_FLIGHT, Device const& device, DescriptorSetLayout const& descriptorSetLayout)
{

    // the for loop helps for automatic sync when adding more DescriptorSetLayout (see its .cpp when adding more buffers) 
    std::map<vk::DescriptorType, uint32_t> countPerType;
    for(auto const& type : descriptorSetLayout.getBindings())
    {
        countPerType[type.descriptorType] += type.descriptorCount;
    }

    std::vector <vk::DescriptorPoolSize> poolSizes;
    for(auto const& [type, count]: countPerType)
    {
        poolSizes.push_back(
            {
                .type = type,
                // the 'count' comes from the amount of descriptors that a Descriptor set contains
                // so if more descriptors are to be added (which means that more buffers are added to a descriptorSet)
                // then this number changes automatically (right now is only 1)
                // this is the total number of descriptors of the same type (e.g. UniformBuffer)
                .descriptorCount = count *  MAX_FRAMES_IN_FLIGHT,
            }
        );
    }

    vk::DescriptorPoolCreateInfo poolInfo{
        // allows for individual descriptor sets detruction 
        // which must be active as vk::raii:DescriptorSets will destroy the underlying Sets 
        .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, 
        .maxSets = MAX_FRAMES_IN_FLIGHT,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data(),
    };

    descriptorPool = vk::raii::DescriptorPool(device.getLogical(), poolInfo);
}