
#pragma once

#include "vulkan/VulkanInclude.hpp"
#include "vulkan/Device.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <stdexcept>
#include <string>

namespace ShaderUtils
{
    [[nodiscard]] inline vk::raii::ShaderModule createShaderModule(
        const std::vector<char>& code,
        Device const& device)
    {
        vk::ShaderModuleCreateInfo createInfo{
            .codeSize = code.size() * sizeof(char),
            .pCode = reinterpret_cast<const uint32_t*>(code.data())
        };

        vk::raii::ShaderModule shaderModule{
            device.getLogical(),
            createInfo
        };

        return shaderModule;
    }

    [[nodiscard]] inline std::vector<char> readFile(
        const std::string& filename)
    {
        // Open the file at the end to determine its size.
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open())
        {
            throw std::runtime_error("Failed to open file: " + filename);
        }

        const auto fileSize = file.tellg();

        if (fileSize < 0)
        {
            throw std::runtime_error("Failed to determine file size: " + filename);
        }

        std::vector<char> buffer(static_cast<std::size_t>(fileSize));

        file.seekg(0, std::ios::beg);

        if (!file.read(buffer.data(), static_cast<std::streamsize>(buffer.size())))
        {
            throw std::runtime_error("Failed to read file: " + filename);
        }

        return buffer;
    }
}
