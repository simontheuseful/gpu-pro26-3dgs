struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};
// vk::binding(binding, set)
// 'binding' has to match the specified binding slot in DescriptorSetLayout.cpp
// 'set' has to match the specified set slot in CommandBuffer.cpp
[[vk::binding(0,0)]]
ConstantBuffer<UniformBuffer> ubo;


static float2 positions[3] = float2[](
    float2(0.0, 0.5),
    float2(-0.5, -0.5),
    float2(0.5, -0.5)
);

static float3 colors[3] = float3[](
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0)
);

struct VertexOutput {
    float3 color;
    float4 sv_position : SV_Position;
};

[shader("vertex")]
VertexOutput vertMain(uint vid : SV_VertexID) {
    VertexOutput output;
    output.sv_position = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(positions[vid], 0.0, 1.0))));
    output.color = colors[vid];
    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput inVert) : SV_Target
{
    float3 color = inVert.color;
    return float4(color, 1.0);
}
