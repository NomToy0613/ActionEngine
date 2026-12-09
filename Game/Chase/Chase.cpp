#include "Chase.h"

#include <iostream>

#include "ActionEngine.h"
#include "Camera.h"
#include "Projection.h"
#include "SceneManager.h"
#include "BMPloader.h"
#include "OBJloader.h"

#include "ChaseConfig.h"
#include "Stage.h"
#include "StageMesh.h"
#include "MeshUtil.h"
#include "PlayerControl.h"
using namespace std;

// GameObject はメッシュやテクスチャのアドレスを持つので、
// 必ずファイルの一番外に置く(関数の中に置くと、関数の終わりで消える)
static Camera     c;
static Projection p;

static Stage stage;

// キャラクター(色はパレット画像から取る)
static Texture  paletteTexture;
static ObjMesh  bearMesh;
static Material bearMaterial;
static ObjMesh  penguinMesh;
static Material penguinMaterial;

// ステージ
static ObjMesh  seaMesh;
static Material seaMaterial;
static ObjMesh  iceMesh;
static Material iceMaterial;
static ObjMesh  icebergMesh;
static Material icebergMaterial;

// マスの上面に立つ位置
static Vector3 StandPosition(Cell cell)
{
    return CellCenter(cell.x, cell.y, LevelTopY(stage.GetLevel(cell.x, cell.y)));
}

void ChaseInitialize()
{
    Scene& scene = SceneManager::GetActiveScene();

    // --- ステージ ---
    if (!stage.Load("Assets/Stages/stage1.txt")) {
        cout << "[警告] ステージを読み込めませんでした\n";
    }
    stage.Print();

    const float W = (float)stage.GetWidth();
    const float H = (float)stage.GetHeight();
    const Vector3 center((W - 1.0f) * kCellSize / 2.0f, 0.0f,
                         (H - 1.0f) * kCellSize / 2.0f);

    // 海:ステージより広い板を水面の高さに
    const float seaHalf = (W > H ? W : H) * kCellSize * 1.5f;
    seaMesh = MakeGroundMesh(seaHalf, 1.0f);
    seaMaterial.fallbackColor = RGB(30, 80, 140);

    GameObject* sea = scene.CreateGameObject("Sea");
    sea->meshRenderer.mesh = &seaMesh;
    sea->meshRenderer.material = seaMaterial;
    sea->hasMeshRenderer = true;
    sea->transform.posi = Vector3(center.x, kWaterY, center.z);

    // 氷の足場(頂点がワールド座標なので、位置は原点のまま)
    iceMesh = MakeIceMesh(stage);
    iceMaterial.fallbackColor = RGB(210, 230, 240);

    GameObject* ice = scene.CreateGameObject("Ice");
    ice->meshRenderer.mesh = &iceMesh;
    ice->meshRenderer.material = iceMaterial;
    ice->hasMeshRenderer = true;

    // 氷山
    icebergMesh = MakeIcebergMesh(stage);
    icebergMaterial.fallbackColor = RGB(235, 245, 250);

    GameObject* iceberg = scene.CreateGameObject("Iceberg");
    iceberg->meshRenderer.mesh = &icebergMesh;
    iceberg->meshRenderer.material = icebergMaterial;
    iceberg->hasMeshRenderer = true;

    cout << "氷の三角形: " << iceMesh.indices.size() / 3
         << " / 氷山の三角形: " << icebergMesh.indices.size() / 3 << "\n";

    // --- キャラクター ---
    if (!BMPLoader::Load("Assets/Textures/palette.bmp", paletteTexture)) {
        cout << "[警告] palette.bmp の読み込みに失敗しました。\n";
    }

    // シロクマ
    if (!ObjLoader::Load("Assets/Models/polar_bear.obj", bearMesh)) {
        cout << "[警告] polar_bear.obj の読み込みに失敗しました。\n";
    }
    bearMaterial.texture = &paletteTexture;
    bearMaterial.fallbackColor = RGB(240, 240, 245);

    GameObject* bear = scene.CreateGameObject("PolarBear");
    bear->meshRenderer.mesh = &bearMesh;
    bear->meshRenderer.material = bearMaterial;
    bear->hasMeshRenderer = true;
    bear->transform.posi = StandPosition(stage.GetPolarBearStart());

    // ペンギン
    if (!ObjLoader::Load("Assets/Models/penguin_blue.obj", penguinMesh)) {
        cout << "[警告] penguin_blue.obj の読み込みに失敗しました。\n";
    }
    penguinMaterial.texture = &paletteTexture;
    penguinMaterial.fallbackColor = RGB(40, 90, 200);

    GameObject* penguin = scene.CreateGameObject("Penguin");
    penguin->meshRenderer.mesh = &penguinMesh;
    penguin->meshRenderer.material = penguinMaterial;
    penguin->hasMeshRenderer = true;
    penguin->transform.posi = StandPosition(stage.GetPenguinStart());

    // --- カメラ:三人称 ---
    c.mode = CameraMode::ThirdPerson;
}

void ChaseUpdate(float deltaTime)
{
    UpdateCamera(c);

    static GameObject* player = nullptr;
    if (player == nullptr) {
        player = SceneManager::GetActiveScene().Find("Penguin");
    }

    MovePlayer(c, player, deltaTime);
}

void ChaseRender(Renderer& renderer)
{
    Matrix4x4 matView = c.view();
    p.aspect = (float)WINDOW_WIDTH / WINDOW_HEIGHT;
    Matrix4x4 matProj = p.projection();

    SceneManager::GetActiveScene().Render(renderer, matView, matProj, c.eye);
}