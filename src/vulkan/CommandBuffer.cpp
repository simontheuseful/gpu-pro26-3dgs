#include "vulkan/CommandBuffer.hpp"

void CommandBuffer::createCommandPool(Device const& device){
    // eResetCommandBuffer flag allows command buffers to be rerecorded individually
    vk::CommandPoolCreateInfo poolInfo{.flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
                                .queueFamilyIndex = device.getQueueIndex()};

    //Each command pool can only allocate command buffers that are submitted on a single type of queue
    // the graphics queue family was chosen to record drawing commands
    commandPool = vk::raii::CommandPool(device.getLogical(), poolInfo);
}

void CommandBuffer::createCommandBuffer(Device const& device, uint8_t MAX_FRAMES_IN_FLIGHT)
{
    // ePrimary allows for submition to a queue for excecution
    vk::CommandBufferAllocateInfo allocInfo{ .commandPool = commandPool, .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = MAX_FRAMES_IN_FLIGHT };

    commandBuffers = vk::raii::CommandBuffers(device.getLogical(), allocInfo);
}

void CommandBuffer::recordCommandBuffer(uint32_t imageIndex,
                                        SwapChain const& swapChain,
                                        RenderTarget const& renderTarget,
                                        bool computePipelineActive,
                                        GraphicsPipeline const& graphicsPipeline,
                                        ComputePipeline const& computePipeline,
                                        DescriptorSet const& descriptorSet)
{
    // NOTE: the difference between frameIndex and imageIndex
    // imageIndex is chosen by the driver, returned by 'aquireNextImage' (it tells us what image will be chosen to render and present)
    // the order is not deterministic! could be 0,2,1 or 2,0,1 (with three swapchain images)
    // frameIndex tells us what set of the per-frame resource can be used while the GPU works with the other one
    auto &commandBuffer = commandBuffers[frameIndex];
    commandBuffer.begin({});

    // TODO: shared passes (gaussian preprocess, sorting) go here, before the split

    // both passes render into the offscreen image of this frame
    // and leave it in eTransferSrcOptimal for the blit
    if (computePipelineActive)
        recordComputePass(renderTarget, computePipeline, descriptorSet);
    else
        recordGraphicsPass(renderTarget, graphicsPipeline, descriptorSet);

    recordBlitToSwapchain(imageIndex, swapChain, renderTarget);

    commandBuffer.end();
}

void CommandBuffer::recordGraphicsPass(RenderTarget const& renderTarget,
                                       GraphicsPipeline const& graphicsPipeline,
                                       DescriptorSet const& descriptorSet)
{
    auto &commandBuffer = commandBuffers[frameIndex];
    vk::Image offscreenImage = *renderTarget.getOffscreenImages()[frameIndex];
    vk::Extent2D extent = renderTarget.getExtent();

    // eUndefined: the old content is discarded, the image gets cleared anyway (loadOp eClear)
    // the src stage is the blit of the last frame that used this image (the fence already covers it, but this keeps validation happy)
    transition_image_layout(
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,
        {},                                                                                     // srcAccessMask
        vk::AccessFlagBits2::eColorAttachmentRead | vk::AccessFlagBits2::eColorAttachmentWrite, // dstAccessMask (read for blending)
        vk::PipelineStageFlagBits2::eTransfer,                                                  // srcStage
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,                                     // dstStage
        offscreenImage
    );

    vk::ClearValue              clearColor     = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
    vk::RenderingAttachmentInfo attachmentInfo = {
        .imageView   = renderTarget.getOffscreenImageViews()[frameIndex],
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear, // what to do with the image before rendering
        .storeOp     = vk::AttachmentStoreOp::eStore,// what to do with the image after rendering
        .clearValue  = clearColor};
    vk::RenderingInfo renderingInfo = {
        .renderArea           = {.offset = {0, 0}, .extent = extent},
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &attachmentInfo};

    commandBuffer.beginRendering(renderingInfo);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, graphicsPipeline.getGraphicsPipeline());
    // the y clip coordinate of OpenGL is inverted compared to vulkan (and glm was implemented for OpelGL)
    // therefore instead of making the proj matrix negative, the correction is done here
    // this avois flipping to frontFace wherever backFace culling was enabled
    commandBuffer.setViewport(0, vk::Viewport(0.0f, static_cast<float>(extent.height),
                              static_cast<float>(extent.width), -static_cast<float>(extent.height), 0.0f, 1.0f));
    commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), extent));
    // this line is what binds the current Set (descriptorSets[frameIndex]) to the index set=0 (which is then also set on the shader)
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, graphicsPipeline.getPipelineLayout(), 0, *descriptorSet.getDescriptorSet()[frameIndex], nullptr);
    commandBuffer.draw(3, 1, 0, 0);
    commandBuffer.endRendering();

    // the rendered image is the source of the blit
    transition_image_layout(
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::ImageLayout::eTransferSrcOptimal,
        vk::AccessFlagBits2::eColorAttachmentWrite,          // srcAccessMask
        vk::AccessFlagBits2::eTransferRead,                  // dstAccessMask
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
        vk::PipelineStageFlagBits2::eTransfer,               // dstStage
        offscreenImage
    );
}

void CommandBuffer::recordComputePass(RenderTarget const& renderTarget,
                                      ComputePipeline const& computePipeline,
                                      DescriptorSet const& descriptorSet)
{
    auto &commandBuffer = commandBuffers[frameIndex];
    vk::Image offscreenImage = *renderTarget.getOffscreenImages()[frameIndex];
    vk::Extent2D extent = renderTarget.getExtent();

    // eUndefined: the compute shader writes every pixel, so the old content can be discarded
    // eGeneral is the layout required for storage images (must match the layout in the descriptor)
    transition_image_layout(
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eGeneral,
        {},                                             // srcAccessMask
        vk::AccessFlagBits2::eShaderStorageWrite,       // dstAccessMask
        vk::PipelineStageFlagBits2::eTransfer,          // srcStage
        vk::PipelineStageFlagBits2::eComputeShader,     // dstStage
        offscreenImage
    );

    // the bind point must be eCompute, otherwise the dispatch does not see the pipeline/descriptors
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, computePipeline.getComputePipeline());
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, computePipeline.getComputePipelineLayout(), 0, *descriptorSet.getDescriptorSet()[frameIndex], nullptr);

    // one thread per pixel with 16x16 workgroups (must match numthreads in the shader)
    // rounded up, so the border pixels also get a thread (the shader skips the ones outside the image)
    constexpr uint32_t WORKGROUP_SIZE = 16;
    commandBuffer.dispatch((extent.width  + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE,
                           (extent.height + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE,
                           1);

    // the written image is the source of the blit
    transition_image_layout(
        vk::ImageLayout::eGeneral,
        vk::ImageLayout::eTransferSrcOptimal,
        vk::AccessFlagBits2::eShaderStorageWrite,       // srcAccessMask
        vk::AccessFlagBits2::eTransferRead,             // dstAccessMask
        vk::PipelineStageFlagBits2::eComputeShader,     // srcStage
        vk::PipelineStageFlagBits2::eTransfer,          // dstStage
        offscreenImage
    );
}

void CommandBuffer::recordBlitToSwapchain(uint32_t imageIndex,
                                          SwapChain const& swapChain,
                                          RenderTarget const& renderTarget)
{
    auto &commandBuffer = commandBuffers[frameIndex];
    vk::Image offscreenImage = *renderTarget.getOffscreenImages()[frameIndex];
    vk::Image swapChainImage = swapChain.getSCImages()[imageIndex];
    vk::Extent2D srcExtent = renderTarget.getExtent();
    vk::Extent2D dstExtent = swapChain.getSCExtent();

    // the src stage eTransfer matches the waitDstStageMask of the presentCompleteSemaphore (see drawFrame)
    // so this barrier (and the blit) waits until the swapchain image is actually acquired
    transition_image_layout(
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eTransferDstOptimal,
        {},                                         // srcAccessMask
        vk::AccessFlagBits2::eTransferWrite,        // dstAccessMask
        vk::PipelineStageFlagBits2::eTransfer,      // srcStage
        vk::PipelineStageFlagBits2::eTransfer,      // dstStage
        swapChainImage
    );

    // the blit converts RGBA16F -> swapchain format (e.g. BGRA8 Unorm) including the channel order
    vk::ImageSubresourceLayers colorLayer{
        .aspectMask     = vk::ImageAspectFlagBits::eColor,
        .mipLevel       = 0,
        .baseArrayLayer = 0,
        .layerCount     = 1};
    vk::ImageBlit blitRegion{
        .srcSubresource = colorLayer,
        .srcOffsets     = std::array<vk::Offset3D, 2>{vk::Offset3D{0, 0, 0},
                                                      vk::Offset3D{static_cast<int32_t>(srcExtent.width), static_cast<int32_t>(srcExtent.height), 1}},
        .dstSubresource = colorLayer,
        .dstOffsets     = std::array<vk::Offset3D, 2>{vk::Offset3D{0, 0, 0},
                                                      vk::Offset3D{static_cast<int32_t>(dstExtent.width), static_cast<int32_t>(dstExtent.height), 1}}};

    commandBuffer.blitImage(offscreenImage, vk::ImageLayout::eTransferSrcOptimal,
                            swapChainImage, vk::ImageLayout::eTransferDstOptimal,
                            blitRegion, vk::Filter::eNearest);

    transition_image_layout(
        vk::ImageLayout::eTransferDstOptimal,
        vk::ImageLayout::ePresentSrcKHR,
        vk::AccessFlagBits2::eTransferWrite,            // srcAccessMask
        {},                                             // dstAccessMask
        vk::PipelineStageFlagBits2::eTransfer,          // srcStage
        vk::PipelineStageFlagBits2::eBottomOfPipe,      // dstStage
        swapChainImage
    );
}

void CommandBuffer::transition_image_layout(
    vk::ImageLayout         old_layout,
    vk::ImageLayout         new_layout,
    vk::AccessFlags2        src_access_mask,
    vk::AccessFlags2        dst_access_mask,
    vk::PipelineStageFlags2 src_stage_mask,
    vk::PipelineStageFlags2 dst_stage_mask,
    vk::Image image)
{
    vk::ImageMemoryBarrier2 barrier = {
        .srcStageMask        = src_stage_mask,
        .srcAccessMask       = src_access_mask,
        .dstStageMask        = dst_stage_mask,
        .dstAccessMask       = dst_access_mask,
        .oldLayout           = old_layout,
        .newLayout           = new_layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = image,
        .subresourceRange    = {
                .aspectMask     = vk::ImageAspectFlagBits::eColor,
                .baseMipLevel   = 0,
                .levelCount     = 1,
                .baseArrayLayer = 0,
                .layerCount     = 1}};
    vk::DependencyInfo dependency_info = {
        .dependencyFlags         = {},
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers    = &barrier};
    commandBuffers[frameIndex].pipelineBarrier2(dependency_info);
}
