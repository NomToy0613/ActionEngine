#include "Chase.h"
#include <iostream>
#include <iterator>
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
#include "Penguin.h"
#include "PolarBear.h"
#include "Food.h"
#include "Input.h"
using namespace std;

// GameObject はメッシュやテクスチャのアドレスを持つので、
// 必ずファイルの一番外に置く(関数の中に置くと、関数の終わりで消える)
static Camera     c;
static Projection p;

static Stage stage;

// キャラクター(色はパレット画像から取る)
static Texture   paletteTexture;
static ObjMesh   bearMesh;
static Material  bearMaterial;
static ObjMesh   penguinMesh;
static Material  penguinMaterial;
static Penguin   penguin;
static PolarBear bear;

// ステージ
static ObjMesh  seaMesh;
static Material seaMaterial;
static ObjMesh  iceMesh;
static Material iceMaterial;
static ObjMesh  icebergMesh;
static Material icebergMaterial;


static ObjMesh  foodMesh;
static Material foodMaterial;
static Food     food;

static GameObject* penguinObj = nullptr;   // やり直しで使うので外に出す
static GameObject* bearObj    = nullptr;

enum class Result { Playing, Clear, Caught };
static Result result = Result::Playing;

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
    seaMaterial.specular  = 0.6f;   
    seaMaterial.shininess = 128.0f;
    seaMaterial.alpha = 0.6f;

    GameObject* sea = scene.CreateGameObject("Sea");
    sea->meshRenderer.mesh = &seaMesh;
    sea->meshRenderer.material = seaMaterial;
    sea->hasMeshRenderer = true;
    sea->transform.posi = Vector3(center.x, kWaterY, center.z);

    // 氷の足場(頂点がワールド座標なので、位置は原点のまま)
    iceMesh = MakeIceMesh(stage);
    iceMaterial.fallbackColor = RGB(210, 230, 240);
    iceMaterial.specular = 0.8f;
    iceMaterial.shininess = 64.0f;

    GameObject* ice = scene.CreateGameObject("Ice");
    ice->meshRenderer.mesh = &iceMesh;
    ice->meshRenderer.material = iceMaterial;
    ice->hasMeshRenderer = true;

    // 氷山
    icebergMesh = MakeIcebergMesh(stage);
    icebergMaterial.fallbackColor = RGB(235, 245, 250);
    icebergMaterial.specular = 0.8f;
    icebergMaterial.shininess = 64.0f;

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
    bearMaterial.specular = 0.1f;
    bearMaterial.shininess = 8.0f;

    bearObj = scene.CreateGameObject("PolarBear");
    bearObj->meshRenderer.mesh = &bearMesh;
    bearObj->meshRenderer.material = bearMaterial;
    bearObj->hasMeshRenderer = true;
    bearObj->transform.posi = StandPosition(stage.GetPolarBearStart());

    bear.Init(bearObj, StandPosition(stage.GetPolarBearStart()));

    // ペンギン
    if (!ObjLoader::Load("Assets/Models/penguin_blue.obj", penguinMesh)) {
        cout << "[警告] penguin_blue.obj の読み込みに失敗しました。\n";
    }
    penguinMaterial.texture = &paletteTexture;
    penguinMaterial.fallbackColor = RGB(40, 90, 200);
    penguinMaterial.specular = 0.3f;
    penguinMaterial.shininess = 16.0f;

    penguinObj = scene.CreateGameObject("Penguin");
    penguinObj->meshRenderer.mesh = &penguinMesh;
    penguinObj->meshRenderer.material = penguinMaterial;
    penguinObj->hasMeshRenderer = true;

    penguin.Init(penguinObj, StandPosition(stage.GetPenguinStart()));

    // 餌 
    if (!ObjLoader::Load("Assets/Models/fish.obj", foodMesh)) {
        cout << "[警告] fish.obj の読み込みに失敗しました。\n";
    }
    foodMaterial.texture       = &paletteTexture;
    foodMaterial.fallbackColor = RGB(250, 140, 60);
    foodMaterial.emissive      = 0.8f;
    food.Init(scene, stage, &foodMesh, foodMaterial); 

    // カメラ:三人称
    c.mode = CameraMode::ThirdPerson;
}
    
static void ResetGame()
{
    penguin.Init(penguinObj, StandPosition(stage.GetPenguinStart()));
    bear.Init(bearObj, StandPosition(stage.GetPolarBearStart()));
    food.Reset();
    result = Result::Playing;
    cout << "スタート! 餌を " << food.GetTotal() << " 個集めよう\n";
}

void ChaseUpdate(float deltaTime)
{
    UpdateCamera(c);

    if (result == Result::Playing) {
        penguin.Update(c, deltaTime, stage);
        bear.Update(deltaTime, stage, penguin.GetPosition());
        food.Update(deltaTime, penguin.GetPosition());

        if (food.AllCollected()) {
            result = Result::Clear;
            cout << "クリア! Spaceでもう一度\n";
        } else if (bear.HasCaught(penguin.GetPosition())) {
            result = Result::Caught;
            cout << "捕まった! Spaceでもう一度\n";
        }
    } else if (Input::GetKeyDown(KeyCode::Space)) {
        ResetGame();
    }

    c.update(penguin.GetPosition());
}

// ペンギンの頭上の電球(点光源)
static PointLight MakeLamp()
{
    PointLight l;
    l.position = penguin.GetPosition();
    l.position.y += kLampHeight;
    l.r = 1.0f; l.g = 0.8f; l.b = 0.5f;   // 暖色
    l.intensity = kLampIntensity;
    return l;
}

// シロクマの頭上からペンギンを照らすサーチライト(スポットライト)
static PointLight MakeSearchLight()
{
    PointLight l;
    l.position = bearObj->transform.posi;
    l.position.y += kSearchHeight;
    l.direction = penguin.GetPosition().sub(l.position).normalize();
    l.r = 0.6f; l.g = 0.8f; l.b = 1.0f;   // 青白い
    l.intensity = kSearchIntensity;
    l.innerDeg  = kSearchInnerDeg;
    l.outerDeg  = kSearchOuterDeg;
    return l;
}

void ChaseRender(Renderer& renderer)
{
    Matrix4x4 matView = c.view();
    p.aspect = (float)WINDOW_WIDTH / WINDOW_HEIGHT;
    Matrix4x4 matProj = p.projection();

    Vector3 sunDir = renderer.GetSunDirection();
    Vector3 center = penguin.GetPosition();                    // 影を作る範囲の中心
    Vector3 lightEye = center.sub(sunDir.ply(30.0f));         // 光の逆向きに30m下がる

    Matrix4x4 m;
    Matrix4x4 lightView = m.lookat(lightEye, center, Vector3(0, 1, 0));
    Matrix4x4 lightProj = m.ortho(40.0f, 40.0f, 1.0f, 80.0f);  // 40m四方、深さ1〜80m

    PointLight lights[] = { MakeLamp(), MakeSearchLight() };
    renderer.SetPointLights(lights, (int)std::size(lights));
    renderer.SetSunIntensity(0.25f);   // 夕暮れくらいの明るさ
    SceneManager::GetActiveScene().RenderShadow(renderer, lightView.ply(lightProj));

    SceneManager::GetActiveScene().Render(renderer, matView, matProj, c.eye);
}