#include "D3D11Context.h"
#include <cstdio>
#include <cstring>

static bool CompileShader(const wchar_t* path, const char* entry, const char* target, ID3DBlob** blob)
{
    Microsoft::WRL::ComPtr<ID3DBlob> errors;
    HRESULT hr = D3DCompileFromFile(
        path, nullptr, nullptr, entry, target,
        D3DCOMPILE_ENABLE_STRICTNESS, 0,
        blob, errors.GetAddressOf());

    if (FAILED(hr)) {
        if (errors) {
            printf("%s\n", static_cast<const char*>(errors->GetBufferPointer()));
        } else {
            printf("Shader file not found: %ls\n", path);
        }
        return false;
    }
    return true;
}


bool D3D11Context::Initialize(HWND hwnd, int width, int height)
{
    m_width  = width;
    m_height = height;

    // 1. スワップチェーンの設定
    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount       = 1;
    scd.BufferDesc.Width  = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow      = hwnd;
    scd.SampleDesc.Count  = 1;
    scd.Windowed          = TRUE;
    scd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;

    // 2. Device / DeviceContext / SwapChain をまとめて生成
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,                    // アダプタ(nullptr = 既定のGPU)
        D3D_DRIVER_TYPE_HARDWARE,   // GPUで動かす
        nullptr,                    // ソフトウェアラスタライザDLL(使わない)
        0,                          // 作成フラグ
        nullptr, 0,                 // 機能レベルの候補(nullptr = 既定のリスト)
        D3D11_SDK_VERSION,
        &scd,
        m_swapChain.GetAddressOf(),
        m_device.GetAddressOf(),
        nullptr,                    // 実際に選ばれた機能レベル(今は不要)
        m_context.GetAddressOf());

    if (FAILED(hr)) return false;

    // 3. バックバッファを取り出して RenderTargetView を作る
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    hr = m_swapChain->GetBuffer(
        0,
        __uuidof(ID3D11Texture2D),
        reinterpret_cast<void**>(backBuffer.GetAddressOf()));
    if (FAILED(hr)) return false;

    hr = m_device->CreateRenderTargetView(
        backBuffer.Get(), nullptr, m_renderTargetView.GetAddressOf());
    if (FAILED(hr)) return false;

    // 4. 深度バッファを作る
    D3D11_TEXTURE2D_DESC dd = {};
    dd.Width            = width;
    dd.Height           = height;
    dd.MipLevels        = 1;
    dd.ArraySize        = 1;
    dd.Format           = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dd.SampleDesc.Count = 1;
    dd.Usage            = D3D11_USAGE_DEFAULT;
    dd.BindFlags        = D3D11_BIND_DEPTH_STENCIL;

    hr = m_device->CreateTexture2D(&dd, nullptr, m_depthBuffer.GetAddressOf());
    if (FAILED(hr)) return false;

    hr = m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr, m_depthView.GetAddressOf());
    if (FAILED(hr)) return false;

    return true;  
}

void D3D11Context::BeginFrame(float r, float g, float b)
{
    const float color[4] = { r, g, b, 1.0f };
    m_context->OMSetRenderTargets(1, m_hdrRTV.GetAddressOf(), m_depthView.Get());
    m_context->ClearRenderTargetView(m_hdrRTV.Get(), color);
    m_context->ClearDepthStencilView(m_depthView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

// src を読んで、target いっぱいに1回描く
void D3D11Context::DrawFullscreen(ID3D11RenderTargetView* target, int w, int h, ID3D11PixelShader* ps, ID3D11ShaderResourceView* src0, ID3D11ShaderResourceView* src1)
{
    m_context->OMSetRenderTargets(1, &target, nullptr);

    D3D11_VIEWPORT vp = {};
    vp.Width    = static_cast<float>(w);
    vp.Height   = static_cast<float>(h);
    vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);

    m_context->IASetInputLayout(nullptr);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->VSSetShader(m_postVS.Get(), nullptr, 0);
    m_context->PSSetShader(ps, nullptr, 0);

    ID3D11ShaderResourceView* srcs[2] = { src0, src1 };
    m_context->PSSetShaderResources(0, 2, srcs);
    m_context->PSSetSamplers(0, 1, m_postSampler.GetAddressOf());
    m_context->Draw(3, 0);

    // 次に描き先として使えるように、読む用から外す
    ID3D11ShaderResourceView* none[2] = {};
    m_context->PSSetShaderResources(0, 2, none);
}

void D3D11Context::EndFrame()
{
    const int bw = m_width / 4, bh = m_height / 4;

    // 1. 明るい分だけ抜き出す
    DrawFullscreen(m_bloom[0].rtv.Get(), bw, bh, m_brightPS.Get(), m_hdrSRV.Get());

    // 2. 横 → 縦のぼかしを4回
    for (int i = 0; i < 4; i++) {
        DrawFullscreen(m_bloom[1].rtv.Get(), bw, bh, m_blurHPS.Get(), m_bloom[0].srv.Get());
        DrawFullscreen(m_bloom[0].rtv.Get(), bw, bh, m_blurVPS.Get(), m_bloom[1].srv.Get());
    }

    // 3. 元の絵とにじみを合わせて画面へ
    DrawFullscreen(m_renderTargetView.Get(), m_width, m_height, m_postPS.Get(), m_hdrSRV.Get(), m_bloom[0].srv.Get());

    m_swapChain->Present(1, 0);
}

bool D3D11Context::InitMeshPipeline()
{
    Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> psBlob;

    if (!CompileShader(L"Shaders/Mesh.hlsl", "VSMain", "vs_5_0", vsBlob.GetAddressOf())) return false;
    if (!CompileShader(L"Shaders/Mesh.hlsl", "PSMain", "ps_5_0", psBlob.GetAddressOf())) return false;

    HRESULT hr = m_device->CreateVertexShader(
        vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, m_meshVS.GetAddressOf());
    if (FAILED(hr)) return false;

    hr = m_device->CreatePixelShader(
        psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, m_meshPS.GetAddressOf());
    if (FAILED(hr)) return false;

    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = m_device->CreateInputLayout(
        layout, 3, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), m_meshLayout.GetAddressOf());
    if (FAILED(hr)) return false;

    // 定数バッファ(毎回の描画でCPUから書き換える)
    D3D11_BUFFER_DESC cbd = {};
    cbd.ByteWidth      = sizeof(PerObjectCB);
    cbd.Usage          = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = m_device->CreateBuffer(&cbd, nullptr, m_perObjectCB.GetAddressOf());
    if (FAILED(hr)) return false;

    cbd.ByteWidth = sizeof(LightsCB);
    hr = m_device->CreateBuffer(&cbd, nullptr, m_lightsCB.GetAddressOf());
    if (FAILED(hr)) return false;

    D3D11_SAMPLER_DESC sd = {};
    sd.Filter        = D3D11_FILTER_ANISOTROPIC;
    sd.MaxAnisotropy = 16;   // 1〜16。大きいほどきれいで少し重い
    sd.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxLOD   = D3D11_FLOAT32_MAX;

    hr = m_device->CreateSamplerState(&sd, m_sampler.GetAddressOf());
    if (FAILED(hr)) return false; 

    // 混ぜ方:新しい色 × α + 元の色 × (1 - α)
    D3D11_BLEND_DESC bd = {};
    D3D11_RENDER_TARGET_BLEND_DESC& rt = bd.RenderTarget[0];
    rt.BlendEnable           = TRUE;
    rt.SrcBlend              = D3D11_BLEND_SRC_ALPHA;
    rt.DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp               = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha         = D3D11_BLEND_ONE;
    rt.DestBlendAlpha        = D3D11_BLEND_ZERO;
    rt.BlendOpAlpha          = D3D11_BLEND_OP_ADD;  
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    hr = m_device->CreateBlendState(&bd, m_alphaBlend.GetAddressOf());
    if (FAILED(hr)) return false;

    // 手前の物には隠れるが、自分は後ろの物を隠さない
    D3D11_DEPTH_STENCIL_DESC dsd = {};
    dsd.DepthEnable    = TRUE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsd.DepthFunc      = D3D11_COMPARISON_LESS;
    hr = m_device->CreateDepthStencilState(&dsd, m_depthReadOnly.GetAddressOf());
    if (FAILED(hr)) return false;

    LightsCB empty = {};
    UpdateLights(empty);

    return true;
}

bool D3D11Context::InitShadowMap()
{
    // 本体:深度として書き、テクスチャとして読む
    D3D11_TEXTURE2D_DESC td = {};
    td.Width            = kShadowSize;
    td.Height           = kShadowSize;
    td.MipLevels        = 1;
    td.ArraySize        = 1;
    td.Format           = DXGI_FORMAT_R32_TYPELESS;
    td.SampleDesc.Count = 1;
    td.Usage            = D3D11_USAGE_DEFAULT;
    td.BindFlags        = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;

    HRESULT hr = m_device->CreateTexture2D(&td, nullptr, m_shadowTex.GetAddressOf());
    if (FAILED(hr)) return false;

    // 書く用の窓口
    D3D11_DEPTH_STENCIL_VIEW_DESC dsv = {};
    dsv.Format        = DXGI_FORMAT_D32_FLOAT;
    dsv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    hr = m_device->CreateDepthStencilView(m_shadowTex.Get(), &dsv, m_shadowDSV.GetAddressOf());
    if (FAILED(hr)) return false;

    // 読む用の窓口
    D3D11_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format              = DXGI_FORMAT_R32_FLOAT;
    srv.ViewDimension       = D3D11_SRV_DIMENSION_TEXTURE2D;
    srv.Texture2D.MipLevels = 1;
    hr = m_device->CreateShaderResourceView(m_shadowTex.Get(), &srv, m_shadowSRV.GetAddressOf());
    if (FAILED(hr)) return false;

    return true;
}

void D3D11Context::DrawMesh(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount, const PerObjectCB& cb, ID3D11ShaderResourceView* texture)
{
    BindGeometry(vertexBuffer, indexBuffer, cb);

    // RS: ビューポート(画面の大きさ)
    D3D11_VIEWPORT vp = {};
    vp.Width    = static_cast<float>(m_width);
    vp.Height   = static_cast<float>(m_height);
    vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);

    // PS: 色を塗る
    m_context->PSSetShader(m_meshPS.Get(), nullptr, 0);
    m_context->PSSetConstantBuffers(0, 1, m_perObjectCB.GetAddressOf());
    m_context->PSSetConstantBuffers(1, 1, m_lightsCB.GetAddressOf());
    m_context->PSSetShaderResources(0, 1, &texture);
    m_context->PSSetShaderResources(1, 1, m_shadowSRV.GetAddressOf());   // 6-3で追加
    m_context->PSSetSamplers(0, 1, m_sampler.GetAddressOf());

    const bool transparent = cb.alpha < 1.0f;
    if (transparent) {
        m_context->OMSetBlendState(m_alphaBlend.Get(), nullptr, 0xffffffff);
        m_context->OMSetDepthStencilState(m_depthReadOnly.Get(), 0);
    }

    m_context->DrawIndexed(indexCount, 0, 0);

    if (transparent) {   // 元に戻す。忘れると次の影の深度が書けなくなる
        m_context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        m_context->OMSetDepthStencilState(nullptr, 0);
    }
}

void D3D11Context::BeginShadowPass()
{
    // 前のフレームで「読む用」につないだままなので外す(読みながら書くのは禁止)
    ID3D11ShaderResourceView* none = nullptr;
    m_context->PSSetShaderResources(1, 1, &none);

    // 色の描き先は0枚、深度だけシャドウマップへ
    m_context->OMSetRenderTargets(0, nullptr, m_shadowDSV.Get());
    m_context->ClearDepthStencilView(m_shadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    D3D11_VIEWPORT vp = {};
    vp.Width    = static_cast<float>(kShadowSize);
    vp.Height   = static_cast<float>(kShadowSize);
    vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);
}

void D3D11Context::UpdateLights(const LightsCB& lights)
{
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(m_context->Map(m_lightsCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;
    memcpy(mapped.pData, &lights, sizeof(LightsCB));
    m_context->Unmap(m_lightsCB.Get(), 0);
}

void D3D11Context::EndShadowPass() {m_context->OMSetRenderTargets(1, m_hdrRTV.GetAddressOf(), m_depthView.Get());}

void D3D11Context::DrawShadowMesh(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount, const PerObjectCB& cb)
{
    BindGeometry(vertexBuffer, indexBuffer, cb);
    m_context->PSSetShader(nullptr, nullptr, 0);   // 色は塗らない
    m_context->DrawIndexed(indexCount, 0, 0);
}

// 形の準備:画面用と影用の両方で使う
void D3D11Context::BindGeometry(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, const PerObjectCB& cb)
{
    // 定数バッファを書き換える
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(m_context->Map(m_perObjectCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) return;
    memcpy(mapped.pData, &cb, sizeof(PerObjectCB));
    m_context->Unmap(m_perObjectCB.Get(), 0);

    // IA: 頂点とインデックス
    UINT stride = sizeof(GpuVertex);
    UINT offset = 0;
    m_context->IASetInputLayout(m_meshLayout.Get());
    m_context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    m_context->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R32_UINT, 0);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // VS: 頂点の変換
    m_context->VSSetShader(m_meshVS.Get(), nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, m_perObjectCB.GetAddressOf());
}

bool D3D11Context::InitPostProcess()
{
    // 1.0を超える値を持てる紙(1色16ビットの小数)
    D3D11_TEXTURE2D_DESC td = {};
    td.Width            = m_width;
    td.Height           = m_height;
    td.MipLevels        = 1;
    td.ArraySize        = 1;
    td.Format           = DXGI_FORMAT_R16G16B16A16_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage            = D3D11_USAGE_DEFAULT;
    td.BindFlags        = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    if (FAILED(m_device->CreateTexture2D(&td, nullptr, m_hdrTex.GetAddressOf()))) return false;
    if (FAILED(m_device->CreateRenderTargetView(m_hdrTex.Get(), nullptr, m_hdrRTV.GetAddressOf()))) return false;
    if (FAILED(m_device->CreateShaderResourceView(m_hdrTex.Get(), nullptr, m_hdrSRV.GetAddressOf()))) return false;

    Microsoft::WRL::ComPtr<ID3DBlob> vs, ps;
    if (!CompileShader(L"Shaders/PostProcess.hlsl", "VSMain", "vs_5_0", vs.GetAddressOf())) return false;
    if (!CompileShader(L"Shaders/PostProcess.hlsl", "PSMain", "ps_5_0", ps.GetAddressOf())) return false;
    if (FAILED(m_device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, m_postVS.GetAddressOf()))) return false;
    if (FAILED(m_device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, m_postPS.GetAddressOf()))) return false;
    
        // ブルーム用:縦横1/4の紙を2枚(大きさ以外はHDRの紙と同じ設定)
    td.Width  = m_width / 4;
    td.Height = m_height / 4;
    for (BloomTarget& b : m_bloom) {
        if (FAILED(m_device->CreateTexture2D(&td, nullptr, b.tex.GetAddressOf()))) return false;
        if (FAILED(m_device->CreateRenderTargetView(b.tex.Get(), nullptr, b.rtv.GetAddressOf()))) return false;
        if (FAILED(m_device->CreateShaderResourceView(b.tex.Get(), nullptr, b.srv.GetAddressOf()))) return false;
    }

    auto makePS = [&](const char* entry, ID3D11PixelShader** out) {
        Microsoft::WRL::ComPtr<ID3DBlob> blob;
        if (!CompileShader(L"Shaders/PostProcess.hlsl", entry, "ps_5_0", blob.GetAddressOf())) return false;
        return SUCCEEDED(m_device->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, out));
    };
    if (!makePS("PSBright", m_brightPS.GetAddressOf())) return false;
    if (!makePS("PSBlurH",  m_blurHPS.GetAddressOf()))  return false;
    if (!makePS("PSBlurV",  m_blurVPS.GetAddressOf()))  return false;

    // CLAMP:画面の端でぼかすとき、反対側の色を拾わないようにする
    D3D11_SAMPLER_DESC sd = {};
    sd.Filter   = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD   = D3D11_FLOAT32_MAX;
    if (FAILED(m_device->CreateSamplerState(&sd, m_postSampler.GetAddressOf()))) return false;
    return true;
}