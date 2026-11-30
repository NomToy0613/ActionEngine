// Gameupdate.cpp
#include <windows.h>
#include <iostream>
#include <cmath>
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Quaternion.h"
#include "Camera.h"
#include "Projection.h"
#include "Input.h"
#include "Renderer.h"
#include "SceneManager.h" 
#include "ActionEngine.h"

using namespace std;

Camera     c;
Projection p;

void GameUpdate(float deltaTime)
{ 
    c.zoom(Input::GetWheel());

    static bool prevCDown = false;
    bool cDown = Input::GetKey(KeyCode::C);
    if (cDown && !prevCDown) {
        switch(c.mode){
            case CameraMode::FirstPerson:
                c.mode = CameraMode::ThirdPerson;
                printf("Camera: ThirdPerson\n");
                break;
            case CameraMode::ThirdPerson:
                c.mode = CameraMode::Overhead;
                printf("Camera: Overhead\n");
                break;
            case CameraMode::Overhead:
                c.mode = CameraMode::FirstPerson;
                printf("Camera: FirstPerson\n");
                break;
        }
    }
    prevCDown = cDown;

    // マウスによる視点操作（ピッチ・ヨー）
    float mouseDx = 0.0f;
    float mouseDy = 0.0f;

    static POINT prevMousePos = { 0, 0 };
    static bool isDragging = false;

    if (Input::GetKey(KeyCode::LeftMouseButton))
    {
        POINT currentMousePos;
        GetCursorPos(&currentMousePos);

        if (!isDragging)
        {
            isDragging = true;
            prevMousePos = currentMousePos;
        }
        else
        {
            mouseDx = (float)(currentMousePos.x - prevMousePos.x);
            mouseDy = (float)(currentMousePos.y - prevMousePos.y);

            prevMousePos = currentMousePos;
        }
    }
    else
    {
        isDragging = false;
    }

    float sense = 0.002f; // マウス感度
    c.yaw -= mouseDx * sense;

    if (c.mode == CameraMode::Overhead){
        c.overheadPitch += mouseDy * sense;
        if (c.overheadPitch > -0.5f) c.overheadPitch = -0.5f;
        if (c.overheadPitch < -1.5f) c.overheadPitch = -1.5f;
    } else {
        c.pitch += mouseDy * sense;
        if (c.pitch > 1.5f)  c.pitch = 1.5f;
        if (c.pitch < -1.5f) c.pitch = -1.5f;
    }

    // WASDキーによるプレイヤーの移動
    static GameObject* player = nullptr;
    if (!player) player = SceneManager::GetActiveScene().Find("Penguin");

    Vector3 input(0.0f, 0.0f, 0.0f);
    float speed = 5.0f * deltaTime; // 移動速度（1秒間に5ユニット）

    if (Input::GetKey(KeyCode::W))
        input.z += 1.0f;
    if (Input::GetKey(KeyCode::S))
        input.z -= 1.0f;
    if (Input::GetKey(KeyCode::D))
        input.x += 1.0f;
    if (Input::GetKey(KeyCode::A))
        input.x -= 1.0f;

    Vector3 move = c.flatForward().ply(input.z).add(c.flatRight().ply(input.x));

    // キーを読み終えてから正規化する（斜め移動が速くならないように）
    move = move.normalize();

    if (player) {
        if (c.mode == CameraMode::Overhead) {
            c.target = c.target.add(move.ply(speed*2));
        } else {
            player->transform.posi = player->transform.posi.add(move.ply(speed));
            if (move.lensq() > 0.0f) { 
                float angle = atan2f(move.x, move.z);
                player->transform.rota = Quaternion::axis(angle, Vector3(0.0f, 1.0f, 0.0f));
            }
        }
        player->hasMeshRenderer = (c.mode != CameraMode::FirstPerson);
        c.update(player->transform.posi);
    }else{
        c.update(Vector3(0, 0, 0));
    }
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