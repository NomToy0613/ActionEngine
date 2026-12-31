Texture2D hdrTex : register(t0);

struct VSOut { float4 position : SV_POSITION; };

// 頂点バッファなしで、画面全体を覆う大きな三角形を1枚作る
VSOut VSMain(uint id : SV_VertexID)
{
    float2 uv = float2((id << 1) & 2, id & 2);   // (0,0) (2,0) (0,2)
    VSOut o;
    o.position = float4(uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
    return o;
}

float4 PSMain(VSOut input) : SV_TARGET
{
    float3 c = hdrTex.Load(int3(input.position.xy, 0)).rgb;
    return float4(c, 1.0f);   // 今はそのまま写すだけ
}