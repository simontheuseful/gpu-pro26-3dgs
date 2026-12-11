#pragma once 
#include <string>
#include <filesystem>
#include <stdexcept>
#include <happly.h>

#include "vulkan/buffers/GpuTypes.hpp"

// Taken from https://github.com/SiTronXD/vk3dGaussianSplatting/blob/main/vkGaussianSplatting/Engine/ResourceManager.h
class GaussianLoader
{
    public:
    GaussianLoader();

    void loadGaussians(const std::string& filePath);

	std::vector<GaussianData> const&  getGaussians() const {return gaussians;}

    private:
    std::vector<GaussianData> gaussians;

    template<typename T>
	void loadPlyProperty(
		happly::Element& element, 
		const std::string& propertyStr, 
		std::vector<T>& output);

};

template<typename T>
inline void GaussianLoader::loadPlyProperty(
	happly::Element& element,
	const std::string& propertyStr,
	std::vector<T>& output)
{
	assert(output.size() == 0);

	bool hasProperty = element.hasPropertyType<T>(propertyStr);
	assert(hasProperty);

	output = element.getProperty<T>(propertyStr);
}