struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD0;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

cbuffer CameraBuffer : register(b0)
{
    column_major float4x4 view;
    column_major float4x4 proj;
    float3 cameraRight;
    float _padRight;
    float3 cameraUp;
    float _padUp;
};

VSOutput main(VSInput input)
{
    VSOutput output;
    output.position = mul(proj, mul(view, float4(input.position, 1.0)));
    output.uv = input.uv;
    return output;
}
