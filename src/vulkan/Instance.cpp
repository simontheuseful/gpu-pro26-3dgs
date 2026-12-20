#include "Instance.hpp"


void Instance::create()
{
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


std::vector<const char*> Instance::getRequiredInstanceExtensions(){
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