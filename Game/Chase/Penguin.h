#pragma once
#include "Vector3.h"
#include "CharacterController.h"

class GameObject;
class Camera;
class GroundQuery;

class Penguin {
public:
    // 見た目の GameObject と、スタート位置(足元)を渡す
    void Init(GameObject* obj, const Vector3& startPos);

    // 入力を読んで動かす
    void Update(const Camera& cam, float dt, const GroundQuery& ground);

    Vector3 GetPosition() const { return controller.position; }
    bool    IsSwimming()  const { return controller.swimming; }

private:
    GameObject*         object = nullptr;
    CharacterController controller;
};