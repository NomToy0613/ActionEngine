#include <windows.h>
#include <cmath>
#include "Vector3.h"
#include "Quaternion.h"
#include "Input.h"
#include "PlayerControl.h"
using namespace std;

void UpdateCamera(Camera& cam){
    // ズーム
    cam.zoom(Input::GetWheel());

    // Cキーで視点を切り替える
    static bool prevCDown = false;
    bool cDown = Input::GetKey(KeyCode::C);
    if (cDown && !prevCDown) {
        switch (cam.mode) {
            case CameraMode::FirstPerson:
                cam.mode = CameraMode::ThirdPerson;
                break;
            case CameraMode::ThirdPerson:
                cam.mode = CameraMode::Overhead;
                break;
            case CameraMode::Overhead:
                cam.mode = CameraMode::FirstPerson;
                break;
        }
    }
    prevCDown = cDown;

    // マウスのドラッグで視点を回す
    float mouseDx = 0.0f;
    float mouseDy = 0.0f;
    static POINT prevMousePos = { 0, 0 };
    static bool isDragging = false;

    if (Input::GetKey(KeyCode::LeftMouseButton)) {
        POINT currentMousePos;
        GetCursorPos(&currentMousePos);

        if (!isDragging) {
            isDragging = true;
            prevMousePos = currentMousePos;
        } else {
            mouseDx = (float)(currentMousePos.x - prevMousePos.x);
            mouseDy = (float)(currentMousePos.y - prevMousePos.y);
            prevMousePos = currentMousePos;
        }
    } else {
        isDragging = false;
    }

    float sense = 0.002f;
    cam.yaw -= mouseDx * sense;

    if (cam.mode == CameraMode::Overhead) {
        cam.overheadPitch += mouseDy * sense;
        if (cam.overheadPitch > -0.5f) cam.overheadPitch = -0.5f;
        if (cam.overheadPitch < -1.5f) cam.overheadPitch = -1.5f;
    } else {
        cam.pitch += mouseDy * sense;
        if (cam.pitch > 1.5f) cam.pitch = 1.5f;
        if (cam.pitch < -1.5f) cam.pitch = -1.5f;
    }
}

void MovePlayer(Camera& cam, GameObject* player, float deltaTime){
    if(player == nullptr){
        cam.update(Vector3(0.0f, 0.0f, 0.0f));
        return;
    }

    // 入力から移動の向きを作る
    Vector3 input(0.0f, 0.0f, 0.0f);
    if (Input::GetKey(KeyCode::W)) input.z += 1.0f;
    if (Input::GetKey(KeyCode::S)) input.z -= 1.0f;
    if (Input::GetKey(KeyCode::D)) input.x += 1.0f;
    if (Input::GetKey(KeyCode::A)) input.x -= 1.0f;

    float speed = 5.0f * deltaTime;
    Vector3 move = cam.flatForward().ply(input.z).add(cam.flatRight().ply(input.x));
    move = move.normalize();

    // 動かす
    if (cam.mode == CameraMode::Overhead){
        cam.target = cam.target.add(move.ply(speed * 2.0f));
    }else{
        player->transform.posi = player->transform.posi.add(move.ply(speed));
        if (move.lensq() > 0.0f){
            float angle = atan2f(move.x, move.z);
            player->transform.rota = Quaternion::axis(angle, Vector3(0.0f, 1.0f, 0.0f));
        }
    }

    // 表示とカメラの追従
    player->hasMeshRenderer = (cam.mode != CameraMode::FirstPerson);
    cam.update(player->transform.posi);
}

Vector3 GetMoveInput(const Camera& cam)
{
    Vector3 input(0.0f, 0.0f, 0.0f);
    if (Input::GetKey(KeyCode::W)) input.z += 1.0f;
    if (Input::GetKey(KeyCode::S)) input.z -= 1.0f;
    if (Input::GetKey(KeyCode::D)) input.x += 1.0f;
    if (Input::GetKey(KeyCode::A)) input.x -= 1.0f;

    Vector3 move = cam.flatForward().ply(input.z).add(cam.flatRight().ply(input.x));
    if (move.lensq() > 0.0f) move = move.normalize();   // 長さ0は正規化しない(0で割らないように)
    return move;
}