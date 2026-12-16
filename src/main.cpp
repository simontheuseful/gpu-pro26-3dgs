#include "vulkan/VulkanInclude.hpp"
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
#include <limits>
#include <algorithm>


// compile time evaluation of this expression 
constexpr uint8_t MAX_FRAMES_IN_FLIGHT = 2;

// enable validation layers for debug checking only when on Debug mode (NDEBUG)
const std::vector<char const*> validationLayers={
	"VK_LAYER_KHRONOS_validation"
};

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else 
constexpr bool enableValidationLayers = true;
#endif

class Application
{
  private:
	Camera camera;
	Window window;
	vk::raii::Context context;
	vk::raii::Instance instance = nullptr;	
	vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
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
	bool COMPUTEPIPELINEACTIVE = true;

  public:
	void run()
	{
		window.initWindow(camera);
		gaussianLoader.loadGaussians(ASSET_DIR "single_gaussian.ply");
		initVulkan();
		mainLoop();
		window.cleanup();
	}

  private:


	void initVulkan()
	{
		createInstance();
		setupDebugMessenger();
		createSurface();
		device.create(instance, surface); // picks physical device and crates logical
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
		commandBuffer.recordCommandBuffer(imageIndex, swapChain, renderTarget, COMPUTEPIPELINEACTIVE,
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


	void createInstance(){
		constexpr vk::ApplicationInfo appInfo{.pApplicationName = "3DGS Renderer",
											  .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
											  .pEngineName = "No Engine",
											  .engineVersion = VK_MAKE_VERSION(1, 0, 0),
											  .apiVersion = vk::ApiVersion14
		};
	
		// For validation Layers
		std::vector<char const*> requiredLayers;
		if(enableValidationLayers){
			requiredLayers.assign(validationLayers.begin(), validationLayers.end());
		}

		auto layerProperties = context.enumerateInstanceLayerProperties();

        auto unsupportedLayerIt = std::ranges::find_if(requiredLayers, [&layerProperties](auto const &requiredLayer){
																						return std::ranges::none_of(layerProperties,
																							[requiredLayer](auto const &layerProperty){
																								return strcmp(layerProperty.layerName, requiredLayer) == 0;
																							});
		});
		if(unsupportedLayerIt != requiredLayers.end()){
			throw std::runtime_error("Required Layer not supported: " + std::string(*unsupportedLayerIt));
		}

		// Create Extensions
		auto requiredExtensions = getRequiredInstanceExtensions();

		// Check if the required extensions are supported by the Vulkan implementation.
		auto extensionProperties = context.enumerateInstanceExtensionProperties();
		auto unsupportedPropertyIt =
			std::ranges::find_if(requiredExtensions,
									[&extensionProperties](auto const &requiredExtension) {
										return std::ranges::none_of(extensionProperties,
																	[requiredExtension](auto const &extensionProperty)
																	 { return strcmp(extensionProperty.extensionName, requiredExtension) == 0; });
									});

		// find_if returns a pointer to the last element if none satisfied the predicate
		// .end() points one past the last element 
		if (unsupportedPropertyIt != requiredExtensions.end())
		{
			throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
		}


		vk::InstanceCreateInfo createInfo{.pApplicationInfo        = &appInfo,
										.enabledLayerCount       = static_cast<uint32_t>(requiredLayers.size()),
										.ppEnabledLayerNames     = requiredLayers.data(),
										.enabledExtensionCount   = static_cast<uint32_t>(requiredExtensions.size()),
										.ppEnabledExtensionNames = requiredExtensions.data()};

		instance = vk::raii::Instance(context, createInfo);
	}

	void setupDebugMessenger(){
		if (!enableValidationLayers) return;
		vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
															vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
		vk::DebugUtilsMessageTypeFlagsEXT     messageTypeFlags(
				vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
		vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{.messageSeverity = severityFlags,
																			.messageType     = messageTypeFlags,
																			.pfnUserCallback = &debugCallback};
		debugMessenger = instance.createDebugUtilsMessengerEXT( debugUtilsMessengerCreateInfoEXT );
	}
	
	// For the debug messages
	static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT       severity,
														vk::DebugUtilsMessageTypeFlagsEXT              type,
														const vk::DebugUtilsMessengerCallbackDataEXT * pCallbackData,
														void *                                         pUserData)
	{
		// with DebuUtilsMessageSeverityFlagBitsEXT one can filter the severity of the messages so the creation of ressources don't clutter the output
		if(severity & (vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError))
		std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;

		return vk::False;
	}

	void createSurface()
	{
		VkSurfaceKHR _surface;
		if (glfwCreateWindowSurface(*instance, window.getWindow(), nullptr, &_surface) != 0)
		{
			throw std::runtime_error("failed to create window surface!");
		}
		surface = vk::raii::SurfaceKHR(instance, _surface);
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

	std::vector<const char*> getRequiredInstanceExtensions(){
		uint32_t glfwExtensionCount = 0;
		auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		// glfwExtensions is a const char** (pointer) so the addition is pointer arithmetic
		std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

		// providing an explicit callback for handling debug messages
		if(enableValidationLayers){
			extensions.push_back(vk::EXTDebugUtilsExtensionName);
		}

		return extensions;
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
