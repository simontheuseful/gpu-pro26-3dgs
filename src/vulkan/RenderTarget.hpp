#pragma once
#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"

class RenderTarget
{
public:
void create(Device const& device, vk::Extent2D extent, uint8_t MAX_FRAMES_IN_FLIGHT);

std::vector<vk::raii::Image> const& getOffscreenImages() const {return offscreenImages;};
std::vector<vk::raii::ImageView> const& getOffscreenImageViews() const {return offscreenImageViews;};
vk::Format getFormat() const { return format;}
vk::Extent2D getExtent() const { return extent;}

private:
static constexpr vk::Format format = vk::Format::eR16G16B16A16Sfloat;
vk::Extent2D extent;

// declaration order matters: members are destroyed in reverse order (views -> images -> memory)
std::vector<vk::raii::DeviceMemory> deviceMemory;
std::vector<vk::raii::Image> offscreenImages;
std::vector<vk::raii::ImageView> offscreenImageViews;

void createImageView(Device const& device, vk::Image image);
};
