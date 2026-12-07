#include <iostream>
#include "Matrix4x4.h"
#include "Camera.h"
#include "Projection.h"
#include "Renderer.h"
#include "SceneManager.h" 
#include "ActionEngine.h"
#include "PlayerControl.h"
#include "Demo.h"
#include "BMPloader.h"
#include "OBJloader.h"
#include "MeshUtil.h"
using namespace std;

static Camera     c;
static Projection p;

// 白熊
static ObjMesh  g_testMesh;
static Material g_testMaterial;
// ペンギン
static ObjMesh  g_penguinMesh;
static Material g_penguinMaterial;

// 床
static ObjMesh  g_groundMesh;
static Texture  g_groundTexture;
static Material g_groundMaterial;

static Texture g_paletteTexture;

void DemoInitialize(){
    Scene& scene = SceneManager::GetActiveScene();
    if (!BMPLoader::Load("Assets/Textures/palette.bmp", g_paletteTexture)) {
        cout << "[警告] palette.bmp の読み込みに失敗しました。\n";
    }

    if (!ObjLoader::Load("Assets/Models/polar_bear.obj", g_testMesh)) {
        cout << "[警告] polar_bear.obj の読み込みに失敗しました。\n";
    }
    g_testMaterial.texture = &g_paletteTexture;
    g_testMaterial.fallbackColor = RGB(240, 240, 245); // 白熊らしい薄い白

    GameObject* bear1 = scene.CreateGameObject("PolarBear");
    bear1->meshRenderer.mesh = &g_testMesh;
    bear1->meshRenderer.material = g_testMaterial;
    bear1->hasMeshRenderer = true;
    bear1->transform.posi = Vector3(-2.0f, 0.0f, 0.0f);

    if (!ObjLoader::Load("Assets/Models/penguin_blue.obj", g_penguinMesh)) {
        cout << "[警告] penguin_blue.obj の読み込みに失敗しました。\n";
    }
    g_penguinMaterial.texture = &g_paletteTexture;
    g_penguinMaterial.fallbackColor = RGB(40, 90, 200); // 青単色

    GameObject* penguin = scene.CreateGameObject("Penguin");
    penguin->meshRenderer.mesh = &g_penguinMesh;
    penguin->meshRenderer.material = g_penguinMaterial;
    penguin->hasMeshRenderer = true;
    penguin->transform.posi = Vector3(4.0f, 0.0f, 0.0f); // 既存オブジェクトと離した位置

    if(!BMPLoader::Load("Assets/Textures/checker.bmp", g_groundTexture)){
        cout << "[警告] checker.bmp の読み込みに失敗しました。\n";
    }
    g_groundMesh = MakeGroundMesh(20.0f, 20.0f);
    g_groundMaterial.texture = &g_groundTexture;

    GameObject* ground = scene.CreateGameObject("Ground");
    ground->meshRenderer.mesh = &g_groundMesh;
    ground->meshRenderer.material = g_groundMaterial;
    ground->hasMeshRenderer = true;
}

void DemoUpdate(float deltaTime){ 
    UpdateCamera(c);

    static GameObject* player = nullptr;
    if (player == nullptr) {
        player = SceneManager::GetActiveScene().Find("Penguin");
    }

    MovePlayer(c, player, deltaTime);
}

// デモの描画処理
void DemoRender(Renderer& renderer){
    Matrix4x4 matView = c.view();
    p.aspect = (float)WINDOW_WIDTH / WINDOW_HEIGHT;
    Matrix4x4 matProj = p.projection();

    SceneManager::GetActiveScene().Render(renderer, matView, matProj, c.eye);
}