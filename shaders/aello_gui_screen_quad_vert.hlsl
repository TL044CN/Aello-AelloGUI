struct VSInput
{
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

// No camera/view/projection at all - input.position is already NDC, output directly as
// clip-space position. Every Aello_GUI widget is a screen-space primitive built this way
// (see Aello::GUI::Canvas), the same convention Aello_Example's own screen_quad_vert.hlsl
// uses for its screen-space chrome (e.g. PreviewPanelLayer's panel background).
VSOutput main(VSInput input)
{
    VSOutput output;
    output.position = float4(input.position, 0.0, 1.0);
    output.uv = input.uv;
    return output;
}
