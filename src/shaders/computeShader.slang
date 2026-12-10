struct Particle
{
    float4 pos;
    float4 vel;
};

[[vk::binding(0, 0)]]   // binding 0, set 0
RWStructuredBuffer<Particle> particles;

struct Push
{
    float dt;
    uint count;
};

[[vk::push_constant]]
ConstantBuffer<Push> pc;

[shader("compute")]
[numthreads(256, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    uint i = id.x;
    if (i >= pc.count) return;

    Particle p = particles[i];

    float3 acc = -1.5 * p.pos.xyz;

    p.vel.xyz += acc * pc.dt;
    p.pos.xyz += p.vel.xyz * pc.dt;

    particles[i] = p;
}