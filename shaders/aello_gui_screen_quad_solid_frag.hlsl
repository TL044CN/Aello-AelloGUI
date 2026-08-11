struct PSInput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

// Pushed once per solid-colored widget draw (see Aello::GUI::Canvas::getSolidPipeline())
// - panel/window backgrounds, borders, and any other flat-fill widget chrome.
[[vk::push_constant]]
cbuffer ScreenQuadSolidPushConstants
{
    float4 color;
};

float4 main(PSInput input) : SV_TARGET
{
    return color;
}
