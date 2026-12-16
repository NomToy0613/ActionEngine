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
    float3 _pad;        // 16バイトにそろえるための詰め物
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
    float3     _pad2;
};

Texture2D    tex : register(t0);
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

float4 PSMain(PSInput input) : SV_TARGET
{
    // 補間された頂点法線(フォンシェーディング)
    float3 normal = normalize(input.worldNormal);

    // 平行光線:Lambert + 環境光
    float ndotl = saturate(dot(normal, -lightDir));
    float intensity = ambient + (1.0f - ambient) * ndotl;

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
        spec = specular * pow(saturate(dot(R, V)), shininess);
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

    return float4(basecolor * diffuseSum + specSum, 1.0f);
}