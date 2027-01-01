#pragma once
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <d3dcompiler.h>

// メッシュ描画用の頂点(Mesh.hlsl の VSInput と同じ並び)
struct GpuVertex
{
    float position[3];
    float uv[2];
    float normal[3];
};

// Mesh.hlsl の cbuffer PerObject と同じ並び(16バイト単位)
struct PerObjectCB
{
    float world[16];
    float worldViewProj[16];
    float lightDir[3];
    float ambient;
    float color[3];
    float useTexture;
    float eyePos[3];
    float shininess;
    float specular;
    float emissive;
    float sunIntensity;
    float alpha;
};

struct GpuPointLight { 
    float position[3]; 
    float intensity; 
    float color[3]; 
    float cosInner;   
    float direction[3];
    float cosOuter;   
};

struct LightsCB {
    GpuPointLight points[4];
    int   pointCount;
    float shadowOn;           // 1なら影あり
    float _pad[2];
    float lightViewProj[16];  // ワールド座標 → 光から見た座標
};

class D3D11Context
{
public:
    bool Initialize(HWND hwnd, int width, int height);
    void BeginFrame(float r, float g, float b);
    void EndFrame();
    bool InitMeshPipeline();
    bool InitShadowMap();

    ID3D11Device* GetDevice() const { return m_device.Get(); }

    void DrawMesh(ID3D11Buffer* m_vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount, const PerObjectCB& cb, ID3D11ShaderResourceView* texture);
    void UpdateLights(const LightsCB& lights);

    void BeginShadowPass();
    void EndShadowPass();
    void DrawShadowMesh(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount, const PerObjectCB& cb);

    bool InitPostProcess();

private:
    Microsoft::WRL::ComPtr<ID3D11Device>             m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext>      m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain>           m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>   m_renderTargetView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_depthBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView>   m_depthView;
    Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_meshVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_meshPS;
    Microsoft::WRL::ComPtr<ID3D11InputLayout>        m_meshLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer>             m_perObjectCB;
    Microsoft::WRL::ComPtr<ID3D11SamplerState>       m_sampler;
    Microsoft::WRL::ComPtr<ID3D11Buffer>             m_lightsCB;
    Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_shadowTex;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView>   m_shadowDSV;  // 書く用
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_shadowSRV;  // 読む用
    Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_hdrTex;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>   m_hdrRTV;  // 書く用
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_hdrSRV;  // 読む用
    Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_postVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_postPS;
    Microsoft::WRL::ComPtr<ID3D11BlendState>         m_alphaBlend;     // 色を混ぜる設定
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState>  m_depthReadOnly;  // 深度は比べるだけで書かない設定
    
    // ブルーム用の小さい紙。2枚を交互に使う
    struct BloomTarget {
        Microsoft::WRL::ComPtr<ID3D11Texture2D>          tex;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView>   rtv;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    };
    BloomTarget m_bloom[2];
    Microsoft::WRL::ComPtr<ID3D11PixelShader>  m_brightPS, m_blurHPS, m_blurVPS;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_postSampler;

    void DrawFullscreen(ID3D11RenderTargetView* target, int w, int h, ID3D11PixelShader* ps, ID3D11ShaderResourceView* src0, ID3D11ShaderResourceView* src1 = nullptr);

    static constexpr UINT kShadowSize = 2048;   // シャドウマップの一辺
    void BindGeometry(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, const PerObjectCB& cb);

    int m_width  = 0;
    int m_height = 0;
};