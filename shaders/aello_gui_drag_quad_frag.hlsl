struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

// The window's captured appearance, bound once per drag by
// Aello::GUI::Window::performFreezeCapture() (see Aello::GUI::Canvas::getDragQuadPipeline()).
[[vk::binding(0, 1)]] Texture2D dragTexture : register(t0);
[[vk::binding(0, 1)]] SamplerState dragSampler : register(s0);

float4 main(PSInput input) : SV_TARGET
{
    return dragTexture.Sample(dragSampler, input.uv);
}
