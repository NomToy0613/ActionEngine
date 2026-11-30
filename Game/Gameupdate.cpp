#include "Matrix4x4.h"
#include "Camera.h"
#include "Projection.h"
#include "Renderer.h"
#include "SceneManager.h" 
#include "ActionEngine.h"
#include "PlayerControl.h"
using namespace std;

Camera     c;
Projection p;

void GameUpdate(float deltaTime){ 
    UpdateCamera(c);

    static GameObject* player = nullptr;
    if (player == nullptr) {
        player = SceneManager::GetActiveScene().Find("Penguin");
    }

    MovePlayer(c, player, deltaTime);
}

// Application::Run() から毎フレーム呼ばれる描画処理。
// world/view/proj/eyeの計算とRendererへのセットをここに集約することで、
// Application側はGameRenderを呼ぶだけで済み、エンジンとゲームロジックの境界を保つ
void GameRender(Renderer& renderer)
{
    Matrix4x4 matView = c.view();
    p.aspect = (float)WINDOW_WIDTH / WINDOW_HEIGHT;
    Matrix4x4 matProj = p.projection();

    SceneManager::GetActiveScene().Render(renderer, matView, matProj, c.eye);
}