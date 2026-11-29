#pragma once

#include <vulkan/VulkanInclude.hpp>

#include "vulkan/Device.hpp"

class DescriptorSetLayout
{
public:
    std::vector<vk::DescriptorSetLayoutBinding> const& getBindings() const {return bindings; };
    vk::raii::DescriptorSetLayout const& getDescriptorSetLayout() const { return descriptorSetLayout;}

    void create(Device const& device);

private:
    std::vector<vk::DescriptorSetLayoutBinding> bindings;
    vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
};

