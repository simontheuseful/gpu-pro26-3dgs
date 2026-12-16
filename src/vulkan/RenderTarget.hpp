#pragma once
#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"

class RenderTarget
{
public:
void create(Device const& device, SwapChain const& swapChain, uint8_t MAX_FRAMES_IN_FLIGHT);

std::vector<vk::raii::Image> const& getOffscreenImages() const {return offscreenImages;};
std::vector<vk::raii::ImageView> const& getOffscreenImageViews() const {return offscreenImageViews;};

private:
static constexpr vk::Format format = vk::Format::eR16G16B16A16Sfloat;
vk::Extent2D extent;

std::vector<vk::raii::DeviceMemory> deviceMemory;
std::vector<vk::raii::Image> offscreenImages;
std::vector<vk::raii::ImageView> offscreenImageViews;

};
