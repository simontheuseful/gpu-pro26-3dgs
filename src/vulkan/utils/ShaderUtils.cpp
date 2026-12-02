#include "vulkan/utils/ShaderUtils.hpp"

namespace ShaderUtils
{
    [[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char>& code, Device const& device) 
    {
        vk::ShaderModuleCreateInfo createInfo{.codeSize = code.size() * sizeof(char), .pCode = reinterpret_cast<const uint32_t*>(code.data()) };
        vk::raii::ShaderModule shaderModule{device.getLogical(), createInfo};
        return shaderModule;
    }

    static std::vector<char> readFile(const std::string& filename){
        // std::ios::ate allows to open the file at the end, which allows to determine the size of the file (as the pointer is at the end position)
        std::ifstream file(filename, std::ios::ate, std::ios::binary);

        if(!file.is_open()){
            throw std::runtime_error("Failed to open file");
        }

        std::vector<char> buffer(file.tellg());
        file.seekg(0, std::ios::beg);
        file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

        file.close();
        return buffer;
    }
}