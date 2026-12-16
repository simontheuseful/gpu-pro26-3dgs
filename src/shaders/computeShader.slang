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


[[vk::binding(0, 0)]]   
RWStructuredBuffer<Gaussian> gaussians;


[shader("compute")]
[numthreads(256, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    
}