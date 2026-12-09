#include "Penguin.h"
#include <cmath>
#include "Camera.h"
#include "GameObject.h"
#include "GroundQuery.h"
#include "Input.h"
#include "Quaternion.h"
#include "ChaseConfig.h"
#include "PlayerControl.h"

void Penguin::Init(GameObject* obj, const Vector3& startPos)
{
    object = obj;
    controller.position = startPos;
    controller.verticalSpeed = 0.0f;
    if (object) object->transform.posi = startPos;
    controller.grounded = false;
    controller.swimming = false;
}

void Penguin::Update(const Camera& cam, float dt, const GroundQuery& ground)
{
    if (object == nullptr) return;

    // 進む向き(カメラ基準)と速さ(陸か水か)
    const Vector3 dir   = GetMoveInput(cam);
    const float   speed = controller.swimming ? kPenguinSwimSpeed : kPenguinWalkSpeed;
    const bool    jump  = Input::GetKeyDown(KeyCode::Space);

    controller.Move(dir.ply(speed), jump, dt, ground);

    // 見た目を動かす
    object->transform.posi = controller.position;
    if (dir.lensq() > 0.0f) {
        const float angle = atan2f(dir.x, dir.z);
        object->transform.rota = Quaternion::axis(angle, Vector3(0.0f, 1.0f, 0.0f));
    }

    // 一人称のときは自分の体を隠す
    object->hasMeshRenderer = (cam.mode != CameraMode::FirstPerson);
}