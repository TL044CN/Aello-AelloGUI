struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

[[vk::binding(0, 1)]] Texture2D diffuseTexture : register(t0);
[[vk::binding(0, 1)]] SamplerState diffuseSampler : register(s0);

float4 main(PSInput input) : SV_TARGET
{
    return diffuseTexture.Sample(diffuseSampler, input.uv);
}
