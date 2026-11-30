#pragma once
#include "Camera.h"
#include "GameObject.h"

void UpdateCamera(Camera& cam);
void MovePlayer(Camera& cam, GameObject* player, float deltaTime);
