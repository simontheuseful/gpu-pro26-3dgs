#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Instance.hpp"
#include "vulkan/DebugMessanger.hpp"
#include "vulkan/Camera.hpp"
#include "vulkan/Window.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/RenderTarget.hpp"
#include "vulkan/DescriptorSetLayout.hpp"
#include "vulkan/DescriptorPool.hpp"
#include "vulkan/buffers/UniformBuffer.hpp"
#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/DescriptorSet.hpp"
#include "vulkan/GraphicsPipeline.hpp"
#include "vulkan/ComputePipeline.hpp"
#include "vulkan/CommandBuffer.hpp"

#include "GaussianLoader/GaussianLoader.hpp"

#include <memory>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <map>
#include <algorithm>


// compile time evaluation of this expression 
constexpr uint8_t MAX_FRAMES_IN_FLIGHT = 2;

class Application
{
  private:
	Camera camera;
	Window window;
	Instance instance;
	DebugMessanger debugMessanger;
	vk::raii::SurfaceKHR surface = nullptr;

	GaussianLoader gaussianLoader;

	// order of declaration matters as the members will be destroyed in the opposite order 
	// and swapchain, buffers before the device
	Device device; 
	SwapChain swapChain;
	RenderTarget renderTarget;
	DescriptorSetLayout descriptorSetLayout;
	GraphicsPipeline graphicsPipeline;
	ComputePipeline computePipeline;
	UniformBuffer uniformBuffer;
	GaussianBuffer gaussianBuffer;
	DescriptorPool descriptorPool;
	DescriptorSet descriptorSet;
	CommandBuffer commandBuffer;

	std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
	std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
	std::vector<vk::raii::Fence>     inFlightFences;

	// selects which pipeline renders the frame 
	// TODO : later toggled by a key / button
	bool compute_pipeline_active = false;


  public:
	void run()
	{
		window.initWindow(camera, compute_pipeline_active);
		gaussianLoader.loadGaussians(ASSET_DIR "single_gaussian.ply");
		initVulkan();
		mainLoop();
		window.cleanup();
	}

  private:


	void initVulkan()
	{
		instance.create();
		debugMessanger.create(instance);
		createSurface();
		device.create(instance.getInstance(), surface); // picks physical device and crates logical
		swapChain.create(device, window.getWindow(), surface); //create image Views inside
		renderTarget.create(device, swapChain.getSCExtent(), MAX_FRAMES_IN_FLIGHT);
		descriptorSetLayout.create(device);
		graphicsPipeline.create(device, renderTarget.getFormat(), descriptorSetLayout);
		computePipeline.create(device, descriptorSetLayout);
		commandBuffer.createCommandPool(device);
		gaussianBuffer.createGaussianBuffer(
			gaussianLoader.getGaussians(),
			commandBuffer.getCommandPool(),
			device);
		uniformBuffer.create(MAX_FRAMES_IN_FLIGHT, device);
		// TODO create vertex, index buffers?
		descriptorPool.create(MAX_FRAMES_IN_FLIGHT, device, descriptorSetLayout);
		descriptorSet.create(MAX_FRAMES_IN_FLIGHT, descriptorSetLayout, descriptorPool, device, uniformBuffer, gaussianBuffer, renderTarget);
		commandBuffer.createCommandBuffer(device, MAX_FRAMES_IN_FLIGHT);
		createSyncObjects();
	}

	void mainLoop()
	{
		float lastFrame =static_cast<float>(glfwGetTime());

		while (!glfwWindowShouldClose(window.getWindow()))
		{
			float currentFrame = static_cast<float>(glfwGetTime());
			float deltaTime = currentFrame - lastFrame;
			lastFrame = currentFrame;

			glfwPollEvents(); // this will trigger the callBack methods for Input
			window.processInput(deltaTime);
			drawFrame();
		}

		device.getLogical().waitIdle();
	}

	void drawFrame()
	{
		uint32_t &frameIndex = commandBuffer.getFrameIndex();
		auto fenceResult = device.getLogical().waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
		if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("failed to wait for fence!");
		}
		device.getLogical().resetFences(*inFlightFences[frameIndex]);

		auto [result, imageIndex] = swapChain.getSwapChain().acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[frameIndex], nullptr);

		commandBuffer.getCommandBuffers()[frameIndex].reset();
		commandBuffer.recordCommandBuffer(imageIndex, swapChain, renderTarget, compute_pipeline_active,
		                                  graphicsPipeline, computePipeline, descriptorSet);

		uniformBuffer.updateUniformBuffer(camera, frameIndex, swapChain);

		// this tells the gpu what output has to wait until the swapchain image is available
		// eColorAttachmentOutput was blocked by presentCompleteSemaphore
		// as the swapchain image is no longer the render target, we have to wait until the blit now 
		// so the compute/graphics pipeline can run before the image is free
		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eTransfer);
		const vk::SubmitInfo   submitInfo{.waitSemaphoreCount   = 1,
		                                  .pWaitSemaphores      = &*presentCompleteSemaphores[frameIndex],
		                                  .pWaitDstStageMask    = &waitDestinationStageMask,
		                                  .commandBufferCount   = 1,
		                                  .pCommandBuffers      = &*commandBuffer.getCommandBuffers()[frameIndex],
		                                  .signalSemaphoreCount = 1,
		                                  .pSignalSemaphores    = &*renderFinishedSemaphores[imageIndex]};
		device.getQueue().submit(submitInfo, *inFlightFences[frameIndex]);

		const vk::PresentInfoKHR presentInfoKHR{.waitSemaphoreCount = 1,
												.pWaitSemaphores = &*renderFinishedSemaphores[imageIndex],
												.swapchainCount = 1,
												.pSwapchains = &*swapChain.getSwapChain(),
												.pImageIndices = &imageIndex};
		result = device.getQueue().presentKHR(presentInfoKHR);
		switch (result)
		{
			case vk::Result::eSuccess:
				break;
			case vk::Result::eSuboptimalKHR:
				std::cout << "vk::Queue::presentKHR returned vk::Result::eSuboptimalKHR !\n";
				break;
			default:
				break;        // an unexpected result is returned!
		}

		frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
	}


	void createSurface()
	{
		VkSurfaceKHR _surface;
		if (glfwCreateWindowSurface(*instance.getInstance(), window.getWindow(), nullptr, &_surface) != 0)
		{
			throw std::runtime_error("failed to create window surface!");
		}
		surface = vk::raii::SurfaceKHR(instance.getInstance(), _surface);
	}

	void createSyncObjects(){
		assert(presentCompleteSemaphores.empty() && renderFinishedSemaphores.empty() && inFlightFences.empty());

		// unlike for presentCompleteSemaphores and inFlightFences, this is not determined by MAX_FRAMES_IN_FLIGHT 
		// a swapchain can have more images than MAX_FRAMES_IN_FLIGHT
		// there is no garantee that 'acquireNextImage' returns image indices in the same pattern as frameIndex
		// therefore renderFinishedSemaphores is signaled by imageIndex and not frameIndex
		// otherwise if signaled by frameIndex, the semaphore can be freed even while the GPU is still working on the image
		for(size_t i =0 ; i< swapChain.getSCImages().size(); i++) 
			renderFinishedSemaphores.emplace_back(device.getLogical(), vk::SemaphoreCreateInfo());

		for(size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			presentCompleteSemaphores.emplace_back(device.getLogical(), vk::SemaphoreCreateInfo());
			inFlightFences.emplace_back(device.getLogical(), vk::FenceCreateInfo{.flags = vk::FenceCreateFlagBits::eSignaled});
		}
	}


};

int main()
{
	try
	{
		Application app;
		app.run();
	}
	catch (const std::exception &e)
	{
		std::ofstream log("startup-error.txt", std::ios::app);
		log << e.what() << '\n';
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
