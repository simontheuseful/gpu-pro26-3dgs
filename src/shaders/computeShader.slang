struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};

struct Gaussian {
    float4 pos;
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

    // valid pixels are 0..width-1, so the pixel at x == width is already outside the image
    if (id.x >= width || id.y >= height)
        return;

    // cast to float, otherwise it is an integer division (always 0)
    storageImage[id.xy] = float4(float(id.x) / float(width), float(id.y) / float(height), 0.0f, 1.0f);

}