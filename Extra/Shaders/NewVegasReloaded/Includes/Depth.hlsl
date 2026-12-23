#ifdef TESR_WATER_PASS
float4 TESR_ProjectionData : register(c30);
float4 TESR_CameraData : register(c31);
#else
float4 TESR_ProjectionData;
float4 TESR_CameraData;
#endif

static const float nearZ = TESR_CameraData.x;
static const float farZ = TESR_CameraData.y;
static const float depthRange = farZ - nearZ;

float readDepth(float2 uv)
{
    float z = tex2D(TESR_DepthBuffer, uv).x;
    if (TESR_ProjectionData.x) return nearZ + z * depthRange;
    return nearZ * farZ / (farZ - z * depthRange);
}

float readDepth01(float2 uv)
{
    float z = tex2D(TESR_DepthBuffer, uv).x;
    if (TESR_ProjectionData.x) return z;
    return 2 * nearZ / (nearZ + farZ - z * depthRange);
}

float focusDistance(float z)
{
    return max(0, z - TESR_ProjectionData.w);
}

float2 viewXY(float2 uv)
{
    float2 ndc = uv * float2(2, -2) + float2(-1, 1);
#ifdef TESR_WATER_PASS
    ndc -= TESR_ProjectionTransform._14_24;
#else
    ndc -= TESR_ProjectionTransform._41_42;
#endif
    return ndc / TESR_ProjectionTransform._11_22;
}

float3 reconstructPosition(float2 uv)
{
    float z = readDepth(uv);
    return float3(viewXY(uv) * (TESR_ProjectionData.x ? 1 : z), z);
}

#ifdef TESR_WORLD_RAYS
float3 viewToWorld(float3 v)
{
#ifdef TESR_WATER_PASS
    return mul(v, (float3x3)TESR_ViewTransform);
#else
    return mul((float3x3)TESR_ViewTransform, v);
#endif
}

float3 rayOffset(float2 uv)
{
    return TESR_ProjectionData.x ? viewToWorld(float3(viewXY(uv), 0)) : 0;
}

float3 rayDirection(float2 uv)
{
    return viewToWorld(float3(TESR_ProjectionData.x ? float2(0, 0) : viewXY(uv), 1));
}

float3 toWorld(float2 uv, float depth)
{
    return rayOffset(uv) + rayDirection(uv) * depth;
}
#endif
