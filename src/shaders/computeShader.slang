struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};

struct Gaussian {
    float4 pos;
    float4 scale;
    float4 rot;
    float4 shCoeffs[16];

    float4 col;
    float4 covariance;
};

[[vk::binding(0,0)]]
ConstantBuffer<UniformBuffer> ubo;


[[vk::binding(1, 0)]]   
RWStructuredBuffer<Gaussian> gaussians;

[[vk::binding(2,0)]]
[[vk::image_format("rgba16f")]]
RWTexture2D<float4> storageImage; 


// very simple shader just for debug purposes
[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    uint width, height;
    storageImage.GetDimensions(width, height);

    float debugMult = length(
    gaussians[0].pos +
    gaussians[0].scale +
    gaussians[0].rot +
    gaussians[0].shCoeffs[0] +
    gaussians[0].col +
    gaussians[0].covariance
    );

    // valid pixels are 0..width-1, so the pixel at x == width is already outside the image
    if (id.x >= width || id.y >= height)
        return;

    // cast to float, otherwise it is an integer division (always 0)
    storageImage[id.xy] = float4(float(id.x) / float(width), float(id.y) / float(height), 0.0f, 1.0f) * debugMult;
}