// Hardware-rasterized 3D Gaussian splatting.
// One instance per gaussian, each drawn as a 4-vertex triangle strip (screen-space quad).
// The vertex shader projects the 3D covariance to a 2D covariance (EWA splatting, Zwicker et al.),
// and fits the quad to the ellipse's eigenvectors (3 sigma).
// The fragment shader evaluates the gaussian falloff and outputs premultiplied alpha.

struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
    float4   viewport; // (width, height, 0, 0) in pixels
};

// Must match GaussianData in GpuTypes.hpp (all float4 -> std430 == C++ layout)
struct Gaussian {
    float4 position;     // xyz, w unused
    float4 scale;        // xyz (already exp'd), w unused
    float4 rot;          // quaternion (x, y, z, w)
    float4 shCoeffs[16]; // shCoeffs[0].w = opacity (already sigmoid'd)
    float4 color;
    float4 covariance;
};

// vk::binding(binding, set)
// 'binding' has to match the specified binding slot in DescriptorSetLayout.cpp
// 'set' has to match the specified set slot in CommandBuffer.cpp
[[vk::binding(0,0)]]
ConstantBuffer<UniformBuffer> ubo;

[[vk::binding(1,0)]]
StructuredBuffer<Gaussian> gaussians;

// Triangle strip order for a quad
static const float2 quadCorners[4] = {
    float2(-1.0, -1.0),
    float2( 1.0, -1.0),
    float2(-1.0,  1.0),
    float2( 1.0,  1.0)
};

// How many standard deviations the quad covers
static const float QUAD_SIGMA = 3.0;
static const float3 GAUSSIAN_COLOR = float3(0.0, 0.0, 1.0);

struct VertexOutput {
    float4 sv_position : SV_Position;
    float2 localPos;       // position inside the ellipse in units of standard deviations
    float  opacity;
};

float3x3 quatToMat(float4 q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    // constructor arguments are given row by row
    return float3x3(
        1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y - w * z),       2.0 * (x * z + w * y),
        2.0 * (x * y + w * z),       1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z - w * x),
        2.0 * (x * z - w * y),       2.0 * (y * z + w * x),       1.0 - 2.0 * (x * x + y * y));
}

[shader("vertex")]
VertexOutput vertMain(uint vid : SV_VertexID, uint iid : SV_InstanceID)
{
    VertexOutput output;
    Gaussian g = gaussians[iid];
    float2 corner = quadCorners[vid];

    output.localPos = corner * QUAD_SIGMA;
    output.opacity  = g.shCoeffs[0].w;

    float4x4 modelView = mul(ubo.view, ubo.model);
    float4 viewPos = mul(modelView, float4(g.position.xyz, 1.0));

    // camera looks down -z; cull gaussians behind / too close to the camera
    float t = -viewPos.z;
    if (t < 0.2)
    {
        output.sv_position = float4(0.0, 0.0, 2.0, 1.0); // outside the clip volume -> clipped away
        return output;
    }

    // --- 3D covariance: Sigma = R S S^T R^T
    float3x3 R = quatToMat(normalize(g.rot));
    float3x3 S = float3x3(g.scale.x, 0.0, 0.0,
                          0.0, g.scale.y, 0.0,
                          0.0, 0.0, g.scale.z);
    float3x3 M = mul(R, S);
    float3x3 sigma = mul(M, transpose(M));

    // --- transform covariance into view space: W Sigma W^T
    float3x3 W = float3x3(modelView[0].xyz, modelView[1].xyz, modelView[2].xyz);
    float3x3 covView = mul(W, mul(sigma, transpose(W)));

    // --- Jacobian of the perspective projection, in "pixel-scaled NDC"
    // s = (fx * x / t, fy * y / t), with fx = P00 * width/2, fy = P11 * height/2
    float2 halfViewport = ubo.viewport.xy * 0.5;
    float fx = ubo.proj[0][0] * halfViewport.x;
    float fy = ubo.proj[1][1] * halfViewport.y;

    // clamp x/t and y/t slightly outside the frustum (as in the reference implementation) for stability
    float limX = 1.3 / ubo.proj[0][0];
    float limY = 1.3 / ubo.proj[1][1];
    float tx = clamp(viewPos.x / t, -limX, limX) * t;
    float ty = clamp(viewPos.y / t, -limY, limY) * t;

    // rows: ds/d(x,y,z); d(1/t)/dz = 1/t^2 because t = -z
    float3x3 J = float3x3(fx / t, 0.0,    fx * tx / (t * t),
                          0.0,    fy / t, fy * ty / (t * t),
                          0.0,    0.0,    0.0);
    float3x3 cov2D3 = mul(J, mul(covView, transpose(J)));

    // low-pass filter: every gaussian covers at least ~1 pixel
    float a = cov2D3[0][0] + 0.3;
    float b = cov2D3[0][1];
    float c = cov2D3[1][1] + 0.3;

    // --- eigen decomposition of the 2x2 covariance [[a, b], [b, c]]
    float mid = 0.5 * (a + c);
    float radius = sqrt(max(0.25 * (a - c) * (a - c) + b * b, 0.0));
    float lambda1 = mid + radius;
    float lambda2 = max(mid - radius, 0.1);

    float2 v1;
    if (abs(b) > 1e-6)
        v1 = normalize(float2(b, lambda1 - a));
    else
        v1 = (a >= c) ? float2(1.0, 0.0) : float2(0.0, 1.0);
    float2 v2 = float2(-v1.y, v1.x);

    // quad corner offset in pixels, aligned to the ellipse axes
    float2 offsetPixels = QUAD_SIGMA * (corner.x * sqrt(lambda1) * v1 + corner.y * sqrt(lambda2) * v2);

    float4 clipPos = mul(ubo.proj, viewPos);
    // pixel offset -> NDC offset, multiplied by w so it survives the perspective divide
    clipPos.xy += (offsetPixels / halfViewport) * clipPos.w;
    output.sv_position = clipPos;

    return output;
}

[shader("fragment")]
float4 fragMain(VertexOutput input) : SV_Target
{
    // because the quad is aligned to the eigenvectors and scaled by sqrt(lambda),
    // d^T Sigma2D^-1 d reduces to the squared length of localPos
    float power = -0.5 * dot(input.localPos, input.localPos);
    float alpha = min(0.99, input.opacity * exp(power));
    if (alpha < 1.0 / 255.0)
        discard;

    // premultiplied alpha (blend: ONE, ONE_MINUS_SRC_ALPHA)
    return float4(GAUSSIAN_COLOR * alpha, alpha);
}
