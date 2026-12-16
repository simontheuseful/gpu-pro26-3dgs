#pragma once 

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/DescriptorSetLayout.hpp"
#include "vulkan/DescriptorPool.hpp"
#include "vulkan/buffers/UniformBuffer.hpp"
#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/RenderTarget.hpp"

class DescriptorSet
{
public:
    std::vector<vk::raii::DescriptorSet> const& getDescriptorSet() const {return descriptorSets;};

    void create(uint8_t MAX_FRAMES_IN_FLIGHT,
                DescriptorSetLayout const& layout, 
                DescriptorPool const& descriptorPool,
                Device const& device,
                UniformBuffer const& uniformBuffer,
                GaussianBuffer const& gaussianBuffer,
                RenderTarget const& offscreenImage
                );

private:
    std::vector<vk::raii::DescriptorSet> descriptorSets;

};

