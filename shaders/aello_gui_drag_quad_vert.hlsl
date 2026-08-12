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

// Pushed once per frame while a Window is drag-frozen (see Aello::GUI::Window's own doc
// comment) - input.position is the quad's absolute NDC position, baked in once at
// freeze-start (same convention as aello_gui_screen_quad_vert.hlsl); offsetNdc is the
// cumulative cursor delta since freeze-start. Added here, in the vertex shader, instead
// of rebuilding the vertex buffer every drag-move frame - a drag only ever updates one
// push-constant value per draw this way, the same "static local mesh + per-frame
// push-constant translation" pattern Aello_Example's RLightMarker already uses.
[[vk::push_constant]]
cbuffer DragQuadPushConstants
{
    float2 offsetNdc;
};

VSOutput main(VSInput input)
{
    VSOutput output;
    output.position = float4(input.position + offsetNdc, 0.0, 1.0);
    output.uv = input.uv;
    return output;
}
