#include "D3D11Renderer.h"
#include <vector>
#include <cstring>
#include <cmath>

// 画面用の色(sRGB)を、光の計算に使うまっすぐな値に戻す
static float ToLinear(float c) {return powf(c, 2.2f);}

D3D11Renderer::D3D11Renderer(int width, int height)
    : width(width), height(height)
{}

bool D3D11Renderer::Initialize(HWND hWnd)
{
    if (!context.Initialize(hWnd, width, height)) return false;
    if (!context.InitMeshPipeline()) return false;
    if (!context.InitShadowMap()) return false;
    if (!context.InitPostProcess()) return false;
    return true;
}

void D3D11Renderer::SetWorld(const Matrix4x4& m)      { matWorld = m; }
void D3D11Renderer::SetView(const Matrix4x4& m)       { matView = m; }
void D3D11Renderer::SetProjection(const Matrix4x4& m) { matProj = m; }
void D3D11Renderer::SetEye(const Vector3& e)          { eye = e; }

void D3D11Renderer::BeginFrame() {context.BeginFrame(ToLinear(0.05f), ToLinear(0.08f), ToLinear(0.18f));}

void D3D11Renderer::EndFrame() {context.EndFrame();}

void D3D11Renderer::DrawMesh(const ObjMesh& mesh, const Material& material)
{
    if (!mesh.IsValid()) return;

    GpuMesh* gpu = GetOrCreateGpuMesh(mesh);
    if (!gpu) return;

    Matrix4x4 matWVP = matWorld.ply(matView).ply(matProj);

    PerObjectCB cb = {};
    memcpy(cb.world,         matWorld.M, sizeof(cb.world));
    memcpy(cb.worldViewProj, matWVP.M,   sizeof(cb.worldViewProj));

    // 光の向きと環境光(ソフトウェア版と同じ値)
    cb.lightDir[0] = sunDir.x;
    cb.lightDir[1] = sunDir.y;
    cb.lightDir[2] = sunDir.z;
    cb.ambient     = 0.08f;

    cb.color[0] = ToLinear(GetRValue(material.fallbackColor) / 255.0f);
    cb.color[1] = ToLinear(GetGValue(material.fallbackColor) / 255.0f);
    cb.color[2] = ToLinear(GetBValue(material.fallbackColor) / 255.0f);

    cb.eyePos[0] = eye.x;
    cb.eyePos[1] = eye.y;
    cb.eyePos[2] = eye.z;

    cb.shininess    = material.shininess;
    cb.specular     = material.specular;
    cb.emissive     = material.emissive;
    cb.sunIntensity = sunIntensity;
    cb.alpha        = material.alpha;

    ID3D11ShaderResourceView* srv = nullptr;
    if (material.texture != nullptr) {
        srv = GetOrCreateTexture(*material.texture);
    }
    cb.useTexture = (srv != nullptr) ? 1.0f : 0.0f;

    context.DrawMesh(gpu->vertexBuffer.Get(), gpu->indexBuffer.Get(), gpu->indexCount, cb, srv);
}

void D3D11Renderer::SetPointLights(const PointLight* lights, int count)
{
    if (count < 0) count = 0;
    if (count > 4) count = 4;

    for (int i = 0; i < count; ++i) {
        frameCB.points[i].position[0] = lights[i].position.x;
        frameCB.points[i].position[1] = lights[i].position.y;
        frameCB.points[i].position[2] = lights[i].position.z;
        // direction はゲーム側で正規化済みの値を受け取る。
        frameCB.points[i].direction[0] = lights[i].direction.x;
        frameCB.points[i].direction[1] = lights[i].direction.y;
        frameCB.points[i].direction[2] = lights[i].direction.z;
        frameCB.points[i].intensity = lights[i].intensity;
        frameCB.points[i].color[0] = lights[i].r;
        frameCB.points[i].color[1] = lights[i].g;
        frameCB.points[i].color[2] = lights[i].b;
        
        if (lights[i].outerDeg > 0.0f) {
            const float toRad = 3.14159265f / 180.0f;
            // 角度は中心軸から片側の角度 (outerDeg=30 なら全角60度)。
            frameCB.points[i].cosInner = cosf(lights[i].innerDeg * toRad);
            frameCB.points[i].cosOuter = cosf(lights[i].outerDeg * toRad);
        } else {
            frameCB.points[i].cosInner = -1.0f;   // 点光源
            frameCB.points[i].cosOuter = -2.0f;
        }
    }

    frameCB.pointCount = count;
    context.UpdateLights(frameCB);
}

D3D11Renderer::GpuMesh* D3D11Renderer::GetOrCreateGpuMesh(const ObjMesh& mesh)
{
    // 既に作ってあればそれを返す
    auto it = meshCache.find(&mesh);
    if (it != meshCache.end()) return &it->second;

    // Vertex → GpuVertex に詰め替える
    std::vector<GpuVertex> vertices(mesh.vertices.size());
    for (size_t i = 0; i < mesh.vertices.size(); i++) {
        const Vertex& v = mesh.vertices[i];
        vertices[i].position[0] = v.position.x;
        vertices[i].position[1] = v.position.y;
        vertices[i].position[2] = v.position.z;
        vertices[i].normal[0] = v.nx;
        vertices[i].normal[1] = v.ny;
        vertices[i].normal[2] = v.nz;
        vertices[i].uv[0] = v.u;
        vertices[i].uv[1] = v.v;
    }

    std::vector<UINT> indices(mesh.indices.begin(), mesh.indices.end());

    GpuMesh gpu;
    ID3D11Device* device = context.GetDevice();

    D3D11_BUFFER_DESC vbd = {};
    vbd.ByteWidth = static_cast<UINT>(sizeof(GpuVertex) * vertices.size());
    vbd.Usage     = D3D11_USAGE_IMMUTABLE;
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA vinit = {};
    vinit.pSysMem = vertices.data();
    if (FAILED(device->CreateBuffer(&vbd, &vinit, gpu.vertexBuffer.GetAddressOf()))) return nullptr;

    D3D11_BUFFER_DESC ibd = {};
    ibd.ByteWidth = static_cast<UINT>(sizeof(UINT) * indices.size());
    ibd.Usage     = D3D11_USAGE_IMMUTABLE;
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA iinit = {};
    iinit.pSysMem = indices.data();
    if (FAILED(device->CreateBuffer(&ibd, &iinit, gpu.indexBuffer.GetAddressOf()))) return nullptr;

    gpu.indexCount = static_cast<UINT>(indices.size());

    auto result = meshCache.emplace(&mesh, gpu);
    return &result.first->second;
}

ID3D11ShaderResourceView* D3D11Renderer::GetOrCreateTexture(const Texture& texture)
{
    auto it = textureCache.find(&texture);
    if (it != textureCache.end()) return it->second.Get();

    if (!texture.IsValid()) return nullptr;

    // RGB(3バイト)→ RGBA(4バイト)に詰め替える
    const size_t pixelCount = static_cast<size_t>(texture.width) * texture.height;
    std::vector<uint8_t> rgba(pixelCount * 4);
    for (size_t i = 0; i < pixelCount; i++) {
        rgba[i * 4 + 0] = texture.pixels[i * 3 + 0];
        rgba[i * 4 + 1] = texture.pixels[i * 3 + 1];
        rgba[i * 4 + 2] = texture.pixels[i * 3 + 2];
        rgba[i * 4 + 3] = 255;
    }

    std::vector<std::vector<uint8_t>> mips;   // 各段の画像
    std::vector<D3D11_SUBRESOURCE_DATA> inits;  
    mips.push_back(std::move(rgba));

    int w = texture.width, h = texture.height;
    while (w > 1 || h > 1) {
        int nw = (w > 1) ? w / 2 : 1;
        int nh = (h > 1) ? h / 2 : 1;
        const std::vector<uint8_t>& src = mips.back();
        std::vector<uint8_t> dst(nw * nh * 4);

        for (int y = 0; y < nh; y++)
        for (int x = 0; x < nw; x++)
        for (int c = 0; c < 4; c++) {
            // 上の段の 2x2 の4ピクセルを足して4で割る
            int x0 = x * 2, x1 = (x * 2 + 1 < w) ? x * 2 + 1 : x * 2;
            int y0 = y * 2, y1 = (y * 2 + 1 < h) ? y * 2 + 1 : y * 2;
            int sum = src[(y0 * w + x0) * 4 + c] + src[(y0 * w + x1) * 4 + c]
                    + src[(y1 * w + x0) * 4 + c] + src[(y1 * w + x1) * 4 + c];
            dst[(y * nw + x) * 4 + c] = (uint8_t)(sum / 4);
        }
        mips.push_back(std::move(dst));
        w = nw; h = nh;
    }    

    w = texture.width;
    for (auto& m : mips) {
        D3D11_SUBRESOURCE_DATA d = {};
        d.pSysMem     = m.data();
        d.SysMemPitch = w * 4;     // その段の1行のバイト数
        inits.push_back(d);
        if (w > 1) w /= 2;
    }
    
    D3D11_TEXTURE2D_DESC td = {};
    td.Width            = texture.width;
    td.Height           = texture.height;
    td.MipLevels        = (UINT)mips.size();
    td.ArraySize        = 1;
    td.Format           = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    td.SampleDesc.Count = 1;
    td.Usage            = D3D11_USAGE_IMMUTABLE;
    td.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

    ID3D11Device* device = context.GetDevice();

    Microsoft::WRL::ComPtr<ID3D11Texture2D> gpuTexture;
    if (FAILED(device->CreateTexture2D(&td, inits.data(), gpuTexture.GetAddressOf()))) return nullptr;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    if (FAILED(device->CreateShaderResourceView(gpuTexture.Get(), nullptr, srv.GetAddressOf()))) return nullptr;

    textureCache[&texture] = srv;
    return srv.Get();
}

bool D3D11Renderer::BeginShadowPass(const Matrix4x4& m)
{
    lightViewProj = m;
    context.BeginShadowPass();
    memcpy(frameCB.lightViewProj, m.M, sizeof(frameCB.lightViewProj));
    frameCB.shadowOn = 1.0f;
    context.UpdateLights(frameCB);
    return true;
}

void D3D11Renderer::DrawShadow(const ObjMesh& mesh)
{
    if (!mesh.IsValid()) return;
    GpuMesh* gpu = GetOrCreateGpuMesh(mesh);
    if (!gpu) return;

    Matrix4x4 matWVP = matWorld.ply(lightViewProj);   // カメラの代わりに光の行列

    PerObjectCB cb = {};
    memcpy(cb.world,         matWorld.M, sizeof(cb.world));
    memcpy(cb.worldViewProj, matWVP.M,   sizeof(cb.worldViewProj));
    context.DrawShadowMesh(gpu->vertexBuffer.Get(), gpu->indexBuffer.Get(), gpu->indexCount, cb);
}

void D3D11Renderer::EndShadowPass() { context.EndShadowPass(); }