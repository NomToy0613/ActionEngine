#include "Chase.h"
#include <iostream>
#include "ActionEngine.h"    
#include "Camera.h"
#include "Projection.h"
#include "SceneManager.h"
#include "BMPloader.h"
#include "OBJloader.h"
#include "Maze.h"
#include "MeshUtil.h"
#include "PlayerControl.h"
using namespace std;

static Camera     c;
static Projection p;


static Texture g_paletteTexture;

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

// 迷路
static Maze maze(21, 21);

void ChaseInitialize(){
    Scene& scene = SceneManager::GetActiveScene();

    maze.Generate(12345);
    const float W = (float)maze.GetWidth();
    const float H = (float)maze.GetHeight();

    if (!BMPLoader::Load("Assets/Textures/palette.bmp", g_paletteTexture)) {
        cout << "[警告] palette.bmp の読み込みに失敗しました。\n";
    }

    // シロクマ
    if (!ObjLoader::Load("Assets/Models/polar_bear.obj", g_testMesh)) {
        cout << "[警告] polar_bear.obj の読み込みに失敗しました。\n";
    }
    g_testMaterial.texture = &g_paletteTexture;
    g_testMaterial.fallbackColor = RGB(240, 240, 245);

    GameObject* bear = scene.CreateGameObject("PolarBear");
    bear->meshRenderer.mesh = &g_testMesh;
    bear->meshRenderer.material = g_testMaterial;
    bear->hasMeshRenderer = true;
    bear->transform.posi = Vector3((W - 2.0f) * kCellSize, 0.0f, (H - 2.0f) * kCellSize);

    // ペンギン
    if (!ObjLoader::Load("Assets/Models/penguin_blue.obj", g_penguinMesh)) {
        cout << "[警告] penguin_blue.obj の読み込みに失敗しました。\n";
    }
    g_penguinMaterial.texture = &g_paletteTexture;
    g_penguinMaterial.fallbackColor = RGB(40, 90, 200);

    GameObject* penguin = scene.CreateGameObject("Penguin");
    penguin->meshRenderer.mesh = &g_penguinMesh;
    penguin->meshRenderer.material = g_penguinMaterial;
    penguin->hasMeshRenderer = true;
    penguin->transform.posi = Vector3(1.0f * kCellSize, 0.0f, 1.0f * kCellSize);

    // 床
    if (!BMPLoader::Load("Assets/Textures/checker.bmp", g_groundTexture)) {
        cout << "[警告] checker.bmp の読み込みに失敗しました。\n";
    }
    g_groundMesh = MakeGroundMesh(W * kCellSize / 2.0f, W);
    g_groundMaterial.texture = &g_groundTexture;

    GameObject* ground = scene.CreateGameObject("Ground");
    ground->meshRenderer.mesh = &g_groundMesh;
    ground->meshRenderer.material = g_groundMaterial;
    ground->hasMeshRenderer = true;
    ground->transform.posi = Vector3((W - 1.0f) * kCellSize / 2.0f, 0.0f,
                                     (H - 1.0f) * kCellSize / 2.0f);

    // ★ ここに壁の GameObject を足す(次のステップ)

    c.mode = CameraMode::FirstPerson;
    c.eyeHeight = 1.5f;
}

void ChaseUpdate(float deltaTime){
    UpdateCamera(c);

    static GameObject* player = nullptr;
    if (player == nullptr) {
        player = SceneManager::GetActiveScene().Find("Penguin");
    }

    MovePlayer(c, player, deltaTime);
}

void ChaseRender(Renderer& renderer){
    Matrix4x4 matView = c.view();
    p.aspect = (float)WINDOW_WIDTH / WINDOW_HEIGHT;
    Matrix4x4 matProj = p.projection();

    SceneManager::GetActiveScene().Render(renderer, matView, matProj, c.eye);
}