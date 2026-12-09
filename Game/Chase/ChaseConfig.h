#pragma once
#include "Vector3.h"

// ---- マス ----
constexpr float kCellSize = 3.0f;        // 1マスの幅

// ---- 高さ ----
constexpr float kWaterY        = 0.0f;   // 水面
constexpr float kIceBaseTop    = 0.5f;   // 0段の氷の上面
constexpr float kStepHeight    = 1.0f;   // 1段の高さ
constexpr float kIceBottomY    = -1.5f;  // 氷の塊の底
constexpr float kIcebergHeight = 4.0f;   // 氷山の高さ

// 段 → 上面の高さ
inline float LevelTopY(int level) { return kIceBaseTop + level * kStepHeight; }

// マス (x, y) の中心のワールド座標
inline Vector3 CellCenter(int x, int y, float worldY = 0.0f)
{
    return Vector3(x * kCellSize, worldY, y * kCellSize);
}