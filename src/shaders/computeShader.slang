struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
};

// Must match GaussianData field order and 16-byte fields in GpuTypes.hpp.
struct Gaussian {
    float4 pos;
    float4 scale;
    float4 rot;
    float4 shCoeffs[16];
    float4 col;
    float4 covariance;
};

[[vk::binding(0, 0)]]
ConstantBuffer<UniformBuffer> ubo;

[[vk::binding(1, 0)]]
StructuredBuffer<Gaussian> gaussians;

[[vk::binding(2, 0)]]
[[vk::image_format("rgba16f")]]
RWTexture2D<float4> storageImage;

float3 rotateByQuaternion(float4 q, float3 v)
{
    return v + 2.0f * cross(q.xyz, cross(q.xyz, v) + q.w * v);
}

float3 evaluateSHColor(Gaussian gaussian, float3 direction)
{
    // SH basis
    const float C0 = 0.2820947918f;
    const float C1 = 0.4886025119f;
    const float C2_0 = 1.0925484306f;
    const float C2_1 = -1.0925484306f;
    const float C2_2 = 0.3153915653f;
    const float C2_3 = -1.0925484306f;
    const float C2_4 = 0.5462742153f;
    const float C3_0 = -0.5900435899f;
    const float C3_1 = 2.8906114426f;
    const float C3_2 = -0.4570457995f;
    const float C3_3 = 0.3731763326f;
    const float C3_4 = -0.4570457995f;
    const float C3_5 = 1.4453057213f;
    const float C3_6 = -0.5900435899f;

    float x = direction.x;
    float y = direction.y;
    float z = direction.z;
    float xx = x * x;
    float yy = y * y;
    float zz = z * z;
    float xy = x * y;
    float yz = y * z;
    float xz = x * z;

    float3 color = C0 * gaussian.shCoeffs[0].rgb;

    color += C1 * (-y * gaussian.shCoeffs[1].rgb
                   + z * gaussian.shCoeffs[2].rgb
                   - x * gaussian.shCoeffs[3].rgb);

    color += C2_0 * xy * gaussian.shCoeffs[4].rgb
           + C2_1 * yz * gaussian.shCoeffs[5].rgb
           + C2_2 * (2.0f * zz - xx - yy) * gaussian.shCoeffs[6].rgb
           + C2_3 * xz * gaussian.shCoeffs[7].rgb
           + C2_4 * (xx - yy) * gaussian.shCoeffs[8].rgb;

    color += C3_0 * y * (3.0f * xx - yy) * gaussian.shCoeffs[9].rgb
           + C3_1 * xy * z * gaussian.shCoeffs[10].rgb
           + C3_2 * y * (4.0f * zz - xx - yy) * gaussian.shCoeffs[11].rgb
           + C3_3 * z * (2.0f * zz - 3.0f * xx - 3.0f * yy) * gaussian.shCoeffs[12].rgb
           + C3_4 * x * (4.0f * zz - xx - yy) * gaussian.shCoeffs[13].rgb
           + C3_5 * z * (xx - yy) * gaussian.shCoeffs[14].rgb
           + C3_6 * x * (xx - 3.0f * yy) * gaussian.shCoeffs[15].rgb;

    // The trained DC coefficients are centered around 0.5 in RGB space
    return clamp(color + 0.5f, 0.0f, 1.0f);
}

[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    uint width, height;
    storageImage.GetDimensions(width, height);
    if (id.x >= width || id.y >= height)
        return;

    uint gaussianCount, gaussianStride;
    gaussians.GetDimensions(gaussianCount, gaussianStride);

    float2 pixel = float2(float(id.x) + 0.5f, float(id.y) + 0.5f);
    float3 accumulatedColor = float3(0.0f, 0.0f, 0.0f);
    float transmittance = 1.0f;

    // Recover camera position from the rigid glm::lookAt view matrix.
    float3 viewTranslation = float3(ubo.view[0][3], ubo.view[1][3], ubo.view[2][3]);
    float3 cameraWorldPosition = -float3(
        ubo.view[0][0] * viewTranslation.x + ubo.view[1][0] * viewTranslation.y + ubo.view[2][0] * viewTranslation.z,
        ubo.view[0][1] * viewTranslation.x + ubo.view[1][1] * viewTranslation.y + ubo.view[2][1] * viewTranslation.z,
        ubo.view[0][2] * viewTranslation.x + ubo.view[1][2] * viewTranslation.y + ubo.view[2][2] * viewTranslation.z);

    // Projection rows are used to form the Jacobian of perspective division.
    float3 projRow0 = float3(ubo.proj[0][0], ubo.proj[0][1], ubo.proj[0][2]);
    float3 projRow1 = float3(ubo.proj[1][0], ubo.proj[1][1], ubo.proj[1][2]);
    float3 projRow3 = float3(ubo.proj[3][0], ubo.proj[3][1], ubo.proj[3][2]);

    for (uint i = 0; i < gaussianCount; ++i)
    {
        Gaussian gaussian = gaussians[i];

        // The loader writes position.w = 0; a Gaussian center is a point, w=1.
        float3 modelPosition = mul(ubo.model, float4(gaussian.pos.xyz, 1.0f)).xyz;
        float4 viewPosition4 = mul(ubo.view, float4(modelPosition, 1.0f));
        float3 viewPosition = viewPosition4.xyz;
        float4 clipPosition = mul(ubo.proj, float4(viewPosition, 1.0f));

        if (clipPosition.w <= 1.0e-6f)
            continue;

        float3 ndc = clipPosition.xyz / clipPosition.w;
        if (ndc.z < 0.0f || ndc.z > 1.0f)
            continue;

        float2 centerPx = float2(
            (ndc.x * 0.5f + 0.5f) * float(width),
            (0.5f - ndc.y * 0.5f) * float(height));

        // Convert the Gaussian's three rotated 1-sigma axes into view space.
        float3 localAxisX = rotateByQuaternion(gaussian.rot, float3(gaussian.scale.x, 0.0f, 0.0f));
        float3 localAxisY = rotateByQuaternion(gaussian.rot, float3(0.0f, gaussian.scale.y, 0.0f));
        float3 localAxisZ = rotateByQuaternion(gaussian.rot, float3(0.0f, 0.0f, gaussian.scale.z));
        float3 axisX = mul(ubo.view, mul(ubo.model, float4(localAxisX, 0.0f))).xyz;
        float3 axisY = mul(ubo.view, mul(ubo.model, float4(localAxisY, 0.0f))).xyz;
        float3 axisZ = mul(ubo.view, mul(ubo.model, float4(localAxisZ, 0.0f))).xyz;

        // Jacobian of (clip.xy / clip.w), converted to pixel coordinates.
        float invW2 = 1.0f / (clipPosition.w * clipPosition.w);
        float3 jacobianX = (projRow0 * clipPosition.w - projRow3 * clipPosition.x)
                         * (0.5f * float(width) * invW2);
        float3 jacobianY = (projRow1 * clipPosition.w - projRow3 * clipPosition.y)
                         * (-0.5f * float(height) * invW2);

        float x0 = dot(jacobianX, axisX);
        float x1 = dot(jacobianX, axisY);
        float x2 = dot(jacobianX, axisZ);
        float y0 = dot(jacobianY, axisX);
        float y1 = dot(jacobianY, axisY);
        float y2 = dot(jacobianY, axisZ);

        // 2D covariance = J * covariance3D * transpose(J), plus a small
        // low-pass term to avoid sub-pixel splats disappearing.
        float covXX = x0 * x0 + x1 * x1 + x2 * x2 + 0.3f;
        float covXY = x0 * y0 + x1 * y1 + x2 * y2;
        float covYY = y0 * y0 + y1 * y1 + y2 * y2 + 0.3f;

        float determinant = covXX * covYY - covXY * covXY;
        if (determinant <= 1.0e-8f)
            continue;

        float2 delta = pixel - centerPx;
        float mid = 0.5f * (covXX + covYY);
        float eigenRadius = sqrt(max(1.0e-6f,
            mid + sqrt(max(0.0f, 0.25f * (covXX - covYY) * (covXX - covYY) + covXY * covXY))));
        float radius = 3.0f * eigenRadius;
        if (abs(delta.x) > radius || abs(delta.y) > radius)
            continue;

        // Inverse covariance (the conic) evaluated at this pixel.
        float mahalanobis = (covYY * delta.x * delta.x
                           - 2.0f * covXY * delta.x * delta.y
                           + covXX * delta.y * delta.y) / determinant;
        float power = -0.5f * mahalanobis;
        if (power > 0.0f)
            continue;

        float alpha = min(0.99f, gaussian.shCoeffs[0].w * exp(power));
        if (alpha < (1.0f / 255.0f))
            continue;

        float3 viewDirection = normalize(modelPosition - cameraWorldPosition);
        float3 color = evaluateSHColor(gaussian, viewDirection);
        accumulatedColor += transmittance * alpha * color;
        transmittance *= (1.0f - alpha);

        if (transmittance < 1.0e-4f)
            break;
    }

    // This pass writes every pixel, so the offscreen target is cleared too.
    storageImage[id.xy] = float4(accumulatedColor, 1.0f);
}
