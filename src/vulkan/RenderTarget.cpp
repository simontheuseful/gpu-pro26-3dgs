#include "vulkan/RenderTarget.hpp"

void RenderTarget::create(Device const &device, SwapChain const &swapChain, uint8_t MAX_FRAMES_IN_FLIGHT)
{
    extent = swapChain.getSCExtent();
    offscreenImages.reserve(MAX_FRAMES_IN_FLIGHT);
    deviceMemory.reserve(MAX_FRAMES_IN_FLIGHT);
    offscreenImageViews.reserve(MAX_FRAMES_IN_FLIGHT);

    // check that everything we need is actually supported
    auto property = device.getPhysical().getFormatProperties(format).optimalTilingFeatures;
    constexpr vk::FormatFeatureFlags required = 
          vk::FormatFeatureFlagBits::eColorAttachment
        | vk::FormatFeatureFlagBits::eColorAttachmentBlend
        | vk::FormatFeatureFlagBits::eBlitSrc
        | vk::FormatFeatureFlagBits::eStorageImage;
    
    if((property & required) != required)
        throw std::runtime_error("offscreen image properties not met");

    vk::ImageCreateInfo offscreenImageInfo{
        .imageType = vk::ImageType::e2D,
        .format = format,
        .extent = {extent.width, extent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eStorage |vk::ImageUsageFlagBits::eTransferSrc ,
        .sharingMode = vk::SharingMode::eExclusive,
        .initialLayout = vk::ImageLayout::eUndefined
    };

    // this follows the same principles as when creating a buffer
    // first create the image, then allocate memory for it 
    for(size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
       auto image = vk::raii::Image(device.getLogical(), offscreenImageInfo);
       // this returns the size in bytes to allocate, the alignment and a bitmask of memory types this image lives in
       vk::MemoryRequirements memReq =  image.getMemoryRequirements();
       vk::MemoryAllocateInfo allocInfo = {
        .allocationSize = memReq.size,
        // Only GPU manipulates this image, therefore no eHostVisible
        .memoryTypeIndex = device.findMemoryType(memReq.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal), 
       };
       vk::raii::DeviceMemory imageMemory = vk::raii::DeviceMemory(device.getLogical(), allocInfo);

       image.bindMemory(*imageMemory, 0);
       offscreenImages.emplace_back(std::move(image));
    }
    


}



