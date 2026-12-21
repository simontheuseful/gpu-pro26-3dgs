#pragma once

#include "vulkan/VulkanInclude.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>

class Instance
{
public:
    void create();
    vk::raii::Instance const& getInstance() const {return instance;};
    bool getEnableValidationLayers() const {return enableValidationLayers;};

private:

    // enable validation layers for debug checking only when on Debug mode (NDEBUG)
    const std::vector<char const*> validationLayers={
        "VK_LAYER_KHRONOS_validation"
    };

    #ifdef NDEBUG
    bool enableValidationLayers = false;
    #else 
    bool enableValidationLayers = true;
    #endif

	vk::raii::Context context;
	vk::raii::Instance instance = nullptr;	

    std::vector<const char*> getRequiredInstanceExtensions();

};
