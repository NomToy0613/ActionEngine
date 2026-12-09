#pragma once
#include "Camera.h"
#include "GameObject.h"

void UpdateCamera(Camera& cam);
void MovePlayer(Camera& cam, GameObject* player, float deltaTime);
// WASD の入力を、カメラの向きに合わせた水平の方向(長さ1、入力がなければ0)にする
Vector3 GetMoveInput(const Camera& cam);