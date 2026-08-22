struct VSInput {
    float2 position : POSITION;
    float2 uv : TEXCOORD0;
};

struct VSOutput {
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

[[vk::push_constant]]
cbuffer DragQuadPushConstants
{
    float2 offsetNdc;
};

VSOutput main(VSInput input) {
    VSOutput output;
    output.position = float4(input.position + offsetNdc, 0.0f, 1.0f);
    output.uv = input.uv;
    return output;
}
