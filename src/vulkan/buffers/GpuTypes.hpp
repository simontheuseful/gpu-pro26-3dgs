#pragma once
#include <glm/glm.hpp>
// this includes all data that will be passed as buffers to the shaders


// uniforms require alignment!!
// Scalars have to be aligned by N (= 4 bytes given 32-bit floats).
// A float2 must be aligned by 2N (= 8 bytes)
// A float3 or float4 must be aligned by 4N (= 16 bytes)
struct CameraUBO 
{
    alignas(16) glm::mat4 model;
    alignas(16) glm::mat4 view;
    alignas(16) glm::mat4 proj;
    alignas(16) glm::vec4 viewport; // (width, height, 0, 0) in pixels, needed to project the covariance
};

// Gaussian from the ply file 
struct GaussianData
{
	// These remain unmodified
	alignas(16) glm::vec4 position; // vec4(x, y, z, 0.0f)
	alignas(16) glm::vec4 scale; // vec4(x, y, z, 0.0f)
	alignas(16) glm::vec4 rot = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
	alignas(16) glm::vec4 shCoeffs[16]{ glm::vec4(0.0f, 0.0f, 0.0f, 1.0f) };	// i == 0 ? vec4(r_00, g_00, b_00, alpha) : vec4(r_lm, g_lm, b_lm, 0.0f)

	// These are modified between GPU passes
	alignas(16) glm::vec4 color; // vec4(r, g, b, alpha)
	alignas(16) glm::vec4 covariance; // vec4(cov.x, cov.y, cov.z, 0.0f)
};
// must match the std430 stride of 'Gaussian' in shader.slang
static_assert(sizeof(GaussianData) == 336, "GaussianData layout must match the shader");
static_assert(sizeof(CameraUBO) == 208, "CameraUBO layout must match the shader");