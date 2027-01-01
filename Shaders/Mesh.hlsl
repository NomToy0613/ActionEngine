cbuffer PerObject : register(b0)
{
    row_major float4x4 world;
    row_major float4x4 worldViewProj;
    float3 lightDir;
    float  ambient;
    float3 color;
    float  useTexture;
    float3 eyePos;
    float  shininess;   // n
    float  specular;    // ks
    float  emissive;    // 自分で光る強さ
    float  sunIntensity;
    float  alpha;       
};

struct PointLight {
    float3 position;
    float  intensity;
    float3 color;
    float  cosInner;   // ここまで100%
    float3 direction;  // 光の中心の向き
    float  cosOuter;   // ここから外は0%
};

cbuffer Lights : register(b1)
{
    PointLight pointLights[4];
    int        pointCount;
    float      shadowOn;
    float2     _pad2;
    row_major float4x4 lightViewProj;
};

Texture2D    tex : register(t0);
Texture2D    shadowMap : register(t1);
SamplerState samp : register(s0);

struct VSInput
{
    float3 position : POSITION;
    float2 uv       : TEXCOORD;
    float3 normal : NORMAL;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float3 worldPos : WORLDPOS;
    float2 uv       : TEXCOORD;
    float3 worldNormal : NORMAL;
};

PSInput VSMain(VSInput input)
{
    float4 p = float4(input.position, 1.0f);

    PSInput output;
    output.position = mul(p, worldViewProj);
    output.worldPos = mul(p, world).xyz;
    output.uv       = input.uv;
    output.worldNormal = mul(float4(input.normal, 0.0f), world).xyz;
    return output;
}

static const int SHADOW_SIZE = 2048;   // D3D11Context.h の kShadowSize と同じ

// 太陽の光が届いていれば1、影なら0(ふちは中間の値)
float SunShadow(float3 worldPos, float ndotl)
{
    if (shadowOn < 0.5f) return 1.0f;

    // 光から見た座標に変換(平行投影なのでwで割らなくてよい)
    float4 lp = mul(float4(worldPos, 1.0f), lightViewProj);

    // -1〜1 を 0〜1 に。画像は上が0なので y は逆
    float2 uv = float2(lp.x * 0.5f + 0.5f, 0.5f - lp.y * 0.5f);

    // シャドウマップの範囲外は影なし
    if (any(uv < 0.0f) || any(uv >= 1.0f) || lp.z > 1.0f) return 1.0f;

    // バイアス:面が光に対して斜めなほど大きくする(tanθ = sinθ / cosθ)
    float n    = max(ndotl, 0.01f);
    float tanT = sqrt(1.0f - n * n) / n;
    float bias = min(0.0001f + 0.0006f * tanT, 0.003f);

    // PCF:周り3x3マスの判定を平均する
    int2  base = int2(uv * SHADOW_SIZE);
    float sum  = 0.0f;
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            int2  p = clamp(base + int2(x, y), 0, SHADOW_SIZE - 1);
            float closest = shadowMap.Load(int3(p, 0)).r;
            sum += (lp.z - bias > closest) ? 0.0f : 1.0f;
        }
    }
    return sum / 9.0f;
}

float4 PSMain(PSInput input) : SV_TARGET
{
     // 補間された頂点法線(フォンシェーディング)
    float3 normal = normalize(input.worldNormal);

    // 平行光線:Lambert + 環境光
    float ndotl = saturate(dot(normal, -lightDir));
    float shadow = SunShadow(input.worldPos, ndotl);
    float intensity = ambient + (1.0f - ambient) * ndotl * shadow * sunIntensity;

    // テクスチャがなければ単色
    float3 basecolor = color;
    if (useTexture > 0.5f) {
        float2 uv = float2(input.uv.x, 1.0f - input.uv.y);
        basecolor = tex.Sample(samp, uv).rgb;
    }

    // 平行光線:鏡面反射
    float3 V = normalize(eyePos - input.worldPos);
    float3 R = reflect(lightDir, normal);
    float spec = 0.0f;
    if (ndotl > 0.0f) {
        spec = sunIntensity * shadow * specular * pow(saturate(dot(R, V)), shininess);
    }

    // 平行光線の結果を初期値にして、点光源を足していく
    float3 diffuseSum = intensity;
    float3 specSum    = spec;

    for (int i = 0; i < pointCount; i++) {
        float3 toLight = pointLights[i].position - input.worldPos;
        float  r2 = dot(toLight, toLight);
        float3 L  = toLight / sqrt(r2);
        float  atten = pointLights[i].intensity / max(r2, 0.25f);  // 1/r²
        float  nl = saturate(dot(normal, L));
        float3 lc = pointLights[i].color * atten;
        float spot = smoothstep(pointLights[i].cosOuter, pointLights[i].cosInner, dot(-L, pointLights[i].direction));
        lc *= spot;

        diffuseSum += lc * nl;
        if (nl > 0.0f) {
            float3 Rp = reflect(-L, normal);
            specSum += lc * specular * pow(saturate(dot(Rp, V)), shininess);
        }
    }

    return float4(basecolor * diffuseSum + specSum + basecolor * emissive, alpha);
}