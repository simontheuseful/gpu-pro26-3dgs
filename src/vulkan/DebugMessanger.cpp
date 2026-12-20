#include "vulkan/DebugMessanger.hpp"


// static and namespace create the same results (to make this function private to this file)
// using an unnamed namespace also prevents errors wihtin the linker if there are multiple 
// definitions of this function in other files 
namespace{
    // For the debug messages
    VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT       severity,
                                                        vk::DebugUtilsMessageTypeFlagsEXT              type,
                                                        const vk::DebugUtilsMessengerCallbackDataEXT * pCallbackData,
                                                        void *                                         pUserData)
    {
        // with DebuUtilsMessageSeverityFlagBitsEXT one can filter the severity of the messages so the creation of ressources don't clutter the output
        if(severity & (vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError))
        std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
    
        return vk::False;
    }
}

void DebugMessanger::create(Instance const& instance){
    if (!instance.getEnableValidationLayers()) return;
    vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                                        vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
    vk::DebugUtilsMessageTypeFlagsEXT     messageTypeFlags(
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
    vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{.messageSeverity = severityFlags,
                                                                        .messageType     = messageTypeFlags,
                                                                        .pfnUserCallback = &debugCallback};
    debugMessenger = instance.getInstance().createDebugUtilsMessengerEXT( debugUtilsMessengerCreateInfoEXT );
}

