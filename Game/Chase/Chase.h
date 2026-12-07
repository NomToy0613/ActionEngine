#pragma once
#include "Renderer.h"

constexpr float kCellSize   = 3.0f;
constexpr float kWallHeight = 5.0f;

void ChaseInitialize();
void ChaseUpdate(float deltaTime);
void ChaseRender(Renderer& renderer);