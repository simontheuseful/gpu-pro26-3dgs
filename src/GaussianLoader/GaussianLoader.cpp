#include "GaussianLoader/GaussianLoader.hpp"

GaussianLoader::GaussianLoader(){

}

// taken from https://github.com/SiTronXD/vk3dGaussianSplatting/blob/main/vkGaussianSplatting/Engine/ResourceManager.cpp
void GaussianLoader::loadGaussians(const std::string &filePath)
{
	// current path should be /gpu-pro26-3dgs
    if(!std::filesystem::exists(filePath))
	{
		std::cout << "WARNING: current path is: " << std::filesystem::current_path() << std::endl;
        throw std::invalid_argument("Gaussian File Path not found" + filePath);
	}


    // load ply file 
    happly::PLYData plyData(filePath);

    // ply files are binary data that stores the information for each property for each gaussian sequentially
    const std::vector<std::string> names = plyData.getElementNames();
    happly::Element& element = plyData.getElement(names[0]);
    // this give us all properties (e.g. position, rotation, ...)
    const std::vector<std::string> propertyNames = element.getPropertyNames();
    // total amount of gaussians
    const size_t count = element.count;

    std::vector<float> gPositionsX;
    std::vector<float> gPositionsY;
    std::vector<float> gPositionsZ;
    loadPlyProperty<float>(element, "x", gPositionsX);
    loadPlyProperty<float>(element, "y", gPositionsY);
    loadPlyProperty<float>(element, "z", gPositionsZ);

    std::vector<float> gScalesX;
	std::vector<float> gScalesY;
	std::vector<float> gScalesZ;
	loadPlyProperty<float>(element, "scale_0", gScalesX);
	loadPlyProperty<float>(element, "scale_1", gScalesY);
	loadPlyProperty<float>(element, "scale_2", gScalesZ);

	std::vector<float> gRot0;
	std::vector<float> gRot1;
	std::vector<float> gRot2;
	std::vector<float> gRot3;
	loadPlyProperty<float>(element, "rot_0", gRot0);
	loadPlyProperty<float>(element, "rot_1", gRot1);
	loadPlyProperty<float>(element, "rot_2", gRot2);
	loadPlyProperty<float>(element, "rot_3", gRot3);

	std::vector<float> gOpacities;
	loadPlyProperty<float>(element, "opacity", gOpacities);

    // spherical harmonics are stored from degree 0 to degree 3 for each gaussian
    // these are for the degree 0 (which makes for the base color of the splat)
	std::vector<float> gRedSh00;
	std::vector<float> gGreenSh00;
	std::vector<float> gBlueSh00;
	loadPlyProperty<float>(element, "f_dc_0", gRedSh00);
	loadPlyProperty<float>(element, "f_dc_1", gGreenSh00);
	loadPlyProperty<float>(element, "f_dc_2", gBlueSh00);

    // these are the rest of the SH degrees (from 1 to 3)
    // each degree d has: 2*d + 1 channels 
    // degree 1 has 3 channels, degree 2 has 5 and degree 3 has 7. In total 15
    uint32_t numRestCoeffs = 15;
    // multiplied by 3 because of RGB
	std::vector<std::vector<float>> gShRest(numRestCoeffs * 3); // vector of vectors (one for each SH rest)
	for (size_t i = 0; i < gShRest.size(); ++i)
	{
		loadPlyProperty<float>(element, "f_rest_" + std::to_string(i), gShRest[i]);
	}


    uint32_t numGaussians = (uint32_t)gPositionsX.size();
	gaussians.resize(numGaussians);
	glm::vec3 minPos(std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max());
	glm::vec3 maxPos(std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest());
	for (uint32_t i = 0; i < numGaussians; ++i)
	{
		GaussianData& gaussian = this->gaussians[i];

		// inverted to match vulkans coordinates
		gaussian.position = glm::vec4(
			gPositionsX[i] * -1.0f,
			gPositionsY[i] * -1.0f,
			gPositionsZ[i],
			0.0f
		);
		gaussian.scale = glm::vec4(
			std::exp(gScalesX[i]),
			std::exp(gScalesY[i]),
			std::exp(gScalesZ[i]),
			0.0f
		);
		{
			gaussian.rot = glm::vec4(
				gRot0[i],
				gRot1[i],
				gRot2[i],
				gRot3[i]
			);
			gaussian.rot = glm::normalize(gaussian.rot);
			gaussian.rot = glm::vec4(
				-gaussian.rot[2],
				-gaussian.rot[3],
				gaussian.rot[0],
				-gaussian.rot[1]
			);
		}

		// for the degree 0
		gaussian.shCoeffs[0] = glm::vec4(
			gRedSh00[i],
			gGreenSh00[i],
			gBlueSh00[i],
			(1.0f / (1.0f + std::exp(-gOpacities[i])))
		);
		// for the Rest of SH
		// keep in mind that this expects files to always have 15 rest coefficients per channel
		for (uint32_t c = 0; c < numRestCoeffs; ++c)
		{
			gaussian.shCoeffs[c + 1] = glm::vec4(
				gShRest[c + numRestCoeffs * 0][i],
				gShRest[c + numRestCoeffs * 1][i],
				gShRest[c + numRestCoeffs * 2][i],
				0.0f
			);
		}

		maxPos.x = std::max(maxPos.x, gaussian.position.x);
		maxPos.y = std::max(maxPos.y, gaussian.position.y);
		maxPos.z = std::max(maxPos.z, gaussian.position.z);

		minPos.x = std::min(minPos.x, gaussian.position.x);
		minPos.y = std::min(minPos.y, gaussian.position.y);
		minPos.z = std::min(minPos.z, gaussian.position.z);



	std::cout << "Total Number of Gaussians read in file " << count << std::endl;

	}
}
