#pragma once
#include <windows.h>
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Texture.h"
#include "Mesh.h"

// メッシュ全体に適用するマテリアル(どのバックエンドでも共通)
struct Material {
    const Texture* texture = nullptr;
    COLORREF fallbackColor = RGB(200, 200, 200);
    float shininess = 32.0f;  // 鏡面反射の鋭さ n
    float specular  = 0.5f;   // 鏡面反射率 ks
};

struct PointLight {
    Vector3 position;
    float r = 1.0f, g = 1.0f, b = 1.0f;
    float intensity = 10.0f;
    Vector3 direction = Vector3(0, -1, 0);  // 既定は真下
    float innerDeg = 0.0f;   // 0なら点光源として扱う
    float outerDeg = 0.0f;
};

// 描画バックエンドの共通インターフェース
class Renderer {
public:
    virtual ~Renderer() = default;

    virtual bool Initialize(HWND hWnd) = 0;

    virtual void SetWorld(const Matrix4x4& matWorld) = 0;
    virtual void SetView(const Matrix4x4& matView) = 0;
    virtual void SetProjection(const Matrix4x4& matProj) = 0;
    virtual void SetEye(const Vector3& eye) = 0;

    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;

    virtual void DrawMesh(const ObjMesh& mesh, const Material& material) = 0;
    virtual void SetPointLights(const PointLight* lights, int count) {};
};