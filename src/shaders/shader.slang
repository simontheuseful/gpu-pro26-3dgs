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


static float2 positions[6] = float2[](
    float2(-1.0, -1.0),
    float2( 1.0, -1.0),
    float2( 1.0,  1.0),

    float2(-1.0, -1.0),
    float2( 1.0,  1.0),
    float2(-1.0,  1.0)
);

static float3 colors[3] = float3[](
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0)
);

struct VertexOutput {
    float2 localPos;
    float4 sv_position : SV_Position;
};

[shader("vertex")]
VertexOutput vertMain(uint vid : SV_VertexID)
{
    VertexOutput output;
    float2 pos = positions[vid];

    output.localPos = pos * 3.0;
    output.sv_position = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(pos * 0.5, 0.0, 1.0))));

    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target
{
    float2 p = input.localPos;

    float distanceSquared = dot(p, p);

    float gaussian = exp(-0.5 * distanceSquared);

    float3 color = float3(0.0, 0.0, 1.0);

    return float4(color * gaussian, 1.0);
}
