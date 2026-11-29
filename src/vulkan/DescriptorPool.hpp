#pragma once 
#include <map>

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/buffers/UniformBuffer.hpp"
#include "vulkan/DescriptorSetLayout.hpp"

class DescriptorPool
{
    public:
    vk::raii::DescriptorPool const& getDescriptorPool() const {return descriptorPool;}

    void create(uint8_t MAX_FRAMES_IN_FLIGHT, Device const& device, DescriptorSetLayout const& descriptorSetLayout);

    private: 

    vk::raii::DescriptorPool descriptorPool = nullptr;

};