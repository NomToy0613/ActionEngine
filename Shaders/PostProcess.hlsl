Texture2D    srcTex   : register(t0);   // 読む絵
Texture2D    bloomTex : register(t1);   // ぼかした光(最後の合成だけで使う)
SamplerState samp     : register(s0);

struct VSOut { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };

static const float EXPOSURE        = 1.0f;   // 露出:カメラの明るさ調整
static const float BLOOM_THRESHOLD = 1.0f;   // これより明るい分だけにじむ
static const float BLOOM_STRENGTH  = 0.5f;   // にじみの強さ

// トーンマッピング(ACESの近似式):明るいほどゆるやかに1へ近づける
float3 ToneMap(float3 x) {return saturate((x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f));}

// 頂点バッファなしで、画面全体を覆う大きな三角形を1枚作る
VSOut VSMain(uint id : SV_VertexID)
{
    float2 uv = float2((id << 1) & 2, id & 2);   // (0,0) (2,0) (0,2)
    VSOut o;
    o.position = float4(uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
    o.uv = uv;
    return o;
}

// 読む絵の1マスの大きさ(uv単位)
float2 TexelSize()
{
    float w, h;
    srcTex.GetDimensions(w, h);
    return 1.0f / float2(w, h);
}

// 1. 縮小しながら、明るい分だけ抜き出す
float4 PSBright(VSOut input) : SV_TARGET
{
    float2 t = TexelSize();
    float3 c = srcTex.Sample(samp, input.uv + t * float2(-1, -1)).rgb
             + srcTex.Sample(samp, input.uv + t * float2( 1, -1)).rgb
             + srcTex.Sample(samp, input.uv + t * float2(-1,  1)).rgb
             + srcTex.Sample(samp, input.uv + t * float2( 1,  1)).rgb;
    c /= 4.0f;

    float b = max(c.r, max(c.g, c.b));
    c *= max(b - BLOOM_THRESHOLD, 0.0f) / max(b, 0.0001f);   // 色合いは変えずに超えた分だけ残す
    return float4(c, 1.0f);
}

// 2. ガウスぼかし:中心ほど重く、周り9マスを平均する
static const float W[5] = { 0.227f, 0.195f, 0.122f, 0.054f, 0.016f };

float4 Blur(float2 uv, float2 dir)
{
    float2 stepUV = TexelSize() * dir;
    float3 sum = srcTex.Sample(samp, uv).rgb * W[0];
    for (int i = 1; i < 5; i++) {
        sum += srcTex.Sample(samp, uv + stepUV * i).rgb * W[i];
        sum += srcTex.Sample(samp, uv - stepUV * i).rgb * W[i];
    }
    return float4(sum, 1.0f);
}
float4 PSBlurH(VSOut input) : SV_TARGET { return Blur(input.uv, float2(1, 0)); }
float4 PSBlurV(VSOut input) : SV_TARGET { return Blur(input.uv, float2(0, 1)); }

// 3. 合成 → トーンマッピング → ガンマ補正
float4 PSMain(VSOut input) : SV_TARGET
{
    float3 c = srcTex.Load(int3(input.position.xy, 0)).rgb;
    c += bloomTex.Sample(samp, input.uv).rgb * BLOOM_STRENGTH;
    c = ToneMap(c * EXPOSURE);
    c = pow(c, 1.0f / 2.2f);
    return float4(c, 1.0f);
}