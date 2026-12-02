#pragma once 

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>


namespace ShaderUtils
{
    [[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char>& code, Device const& device) ;
    static std::vector<char> readFile(const std::string& filename);
}