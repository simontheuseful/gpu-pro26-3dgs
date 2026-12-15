#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Camera.hpp"
#include "vulkan/Window.hpp"
#include "vulkan/Device.hpp"
#include "vulkan/SwapChain.hpp"
#include "vulkan/DescriptorSetLayout.hpp"
#include "vulkan/DescriptorPool.hpp"
#include "vulkan/buffers/UniformBuffer.hpp"
#include "vulkan/buffers/GaussianBuffer.hpp"
#include "vulkan/DescriptorSet.hpp"
#include "vulkan/GraphicsPipeline.hpp"
#include "vulkan/CommandBuffer.hpp"

#include "GaussianLoader/GaussianLoader.hpp"

#include <memory>
#include <cstdlib>
#include <iostream>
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
	DescriptorSetLayout descriptorSetLayout;
	GraphicsPipeline graphicsPipeline;
	UniformBuffer uniformBuffer;
	GaussianBuffer gaussianBuffer;
	DescriptorPool descriptorPool;
	DescriptorSet descriptorSet;
	CommandBuffer commandBuffer;

	vk::raii::Semaphore presentCompleteSemaphore = nullptr;
	vk::raii::Semaphore renderFinishedSemaphore  = nullptr;
	vk::raii::Fence     drawFence                = nullptr;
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

	// Three hardcoded gaussians for testing the hardware rasterizer.
	// Same layout as the loader output: scale already exp'd, opacity (sigmoid'd) in shCoeffs[0].w,
	// rot is a quaternion read by the shader as (x, y, z, w).
	// The model matrix in UniformBuffer moves them to z = -2, in front of the camera.
	static std::vector<GaussianData> createTestGaussians()
	{
		auto makeGaussian = [](glm::vec3 pos, glm::vec3 scale, glm::vec4 rot, float opacity)
		{
			GaussianData g{};
			g.position    = glm::vec4(pos, 0.0f);
			g.scale       = glm::vec4(scale, 0.0f);
			g.rot         = rot;
			g.shCoeffs[0] = glm::vec4(0.0f, 0.0f, 0.0f, opacity);
			g.color       = glm::vec4(0.0f, 0.0f, 1.0f, opacity);
			return g;
		};

		const glm::vec4 identity(0.0f, 0.0f, 0.0f, 1.0f);
		// 45 degrees around z: (0, 0, sin(22.5), cos(22.5))
		const glm::vec4 rotZ45(0.0f, 0.0f, 0.3826834f, 0.9238795f);

		return {
			makeGaussian({-0.6f, 0.0f, 0.0f}, {0.20f, 0.06f, 0.06f}, rotZ45,   0.9f), // tilted ellipse
			makeGaussian({ 0.0f, 0.0f, 0.0f}, {0.12f, 0.12f, 0.12f}, identity, 0.9f), // round
			makeGaussian({ 0.6f, 0.0f, 0.0f}, {0.06f, 0.20f, 0.06f}, identity, 0.9f), // vertical ellipse
		};
	}

	void initVulkan()
	{
		createInstance();
		setupDebugMessenger();
		createSurface();
		device.create(instance, surface); // picks physical device and crates logical
		swapChain.create(device, window.getWindow(), surface); //create image Views inside
		descriptorSetLayout.create(device);
		graphicsPipeline.create(device, swapChain, descriptorSetLayout);
		commandBuffer.createCommandPool(device);
		uniformBuffer.create(MAX_FRAMES_IN_FLIGHT, device);
		// TODO: swap createTestGaussians() for gaussianLoader.getGaussians() to render the .ply data
		gaussianBuffer.createGaussianBuffer(createTestGaussians(), commandBuffer.getCommandPool(), device);
		descriptorPool.create(MAX_FRAMES_IN_FLIGHT, device, descriptorSetLayout);
		descriptorSet.create(MAX_FRAMES_IN_FLIGHT, descriptorSetLayout, descriptorPool, device, uniformBuffer, gaussianBuffer);
		commandBuffer.createCommandBuffer(device);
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
		uint32_t frameIndex = commandBuffer.getFrameIndex();
		auto fenceResult = device.getLogical().waitForFences(*drawFence, vk::True, UINT64_MAX);
		if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("failed to wait for fence!");
		}
		device.getLogical().resetFences(*drawFence);

		auto [result, imageIndex] = swapChain.getSwapChain().acquireNextImage(UINT64_MAX, *presentCompleteSemaphore, nullptr);

		commandBuffer.recordCommandBuffer(imageIndex, swapChain, graphicsPipeline, descriptorSet, gaussianBuffer.getCount());

		device.getQueue().waitIdle();        // NOTE: for simplicity, wait for the queue to be idle before starting the frame
		                         // In the next chapter you see how to use multiple frames in flight and fences to sync

		uniformBuffer.updateUniformBuffer(camera, frameIndex, swapChain);

		// TODO : presentCompleteSemaphore, commandBuffer, renderFinishedSemaphore should be vectors! 
		// and the index should be determined by frameIndex!
		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo   submitInfo{.waitSemaphoreCount   = 1,
		                                  .pWaitSemaphores      = &*presentCompleteSemaphore,
		                                  .pWaitDstStageMask    = &waitDestinationStageMask,
		                                  .commandBufferCount   = 1,
		                                  .pCommandBuffers      = &*commandBuffer.getCommandBuffer(),
		                                  .signalSemaphoreCount = 1,
		                                  .pSignalSemaphores    = &*renderFinishedSemaphore};
		device.getQueue().submit(submitInfo, *drawFence);

		const vk::PresentInfoKHR presentInfoKHR{.waitSemaphoreCount = 1,
												.pWaitSemaphores = &*renderFinishedSemaphore,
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
		presentCompleteSemaphore = vk::raii::Semaphore(device.getLogical(), vk::SemaphoreCreateInfo());
		renderFinishedSemaphore  = vk::raii::Semaphore(device.getLogical(), vk::SemaphoreCreateInfo());
		drawFence                = vk::raii::Fence(device.getLogical(), {.flags = vk::FenceCreateFlagBits::eSignaled});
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
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
