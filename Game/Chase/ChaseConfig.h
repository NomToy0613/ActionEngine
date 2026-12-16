#pragma once
#include "Vector3.h"
#include <cmath>

// マス
constexpr float kCellSize = 3.0f;        // 1マスの幅

// ワールド座標 → マスの番号(マスの中心が kCellSize の倍数なので、四捨五入)
inline int WorldToCell(float v) { return (int)std::floor(v / kCellSize + 0.5f); }

// シロクマ
constexpr float kBearWalkSpeed      = 2.5f;   // 徘徊
constexpr float kBearRunSpeed       = 3.5f;   // 追跡(ペンギンの歩きより少し速い)
constexpr float kBearDashSpeed      = 6.0f;   // ダッシュ(短距離の瞬発)
constexpr float kBearDashTime       = 3.0f;
constexpr float kBearOverheatSpeed  = 1.5f;   // オーバーヒート中(体温が上がって走れない)
constexpr float kBearOverheatTime   = 3.0f;
constexpr float kBearDashCooldown   = 8.0f;   // 次のダッシュまで
constexpr float kBearSwimSpeed      = 3.0f;   // 水中(ペンギンの泳ぎの半分)
constexpr float kBearClimbTime      = 1.0f;   // 1段よじ登るのにかかる時間
constexpr float kBearSightRange     = 18.0f;  // 見える距離
constexpr float kBearSightAngleDeg  = 120.0f; // 見える角度(正面から左右に半分ずつ)
constexpr float kBearLoseTime       = 3.0f;   // 見失ってから追い続ける時間
constexpr float kBearCatchDistance  = 1.5f;   // 捕まえる距離
constexpr float kBearRepathInterval = 0.5f;   // 道を探し直す間隔

// 高さ
constexpr float kWaterY        = 0.0f;   // 水面
constexpr float kIceBaseTop    = 0.5f;   // 0段の氷の上面
constexpr float kStepHeight    = 1.0f;   // 1段の高さ
constexpr float kIceBottomY    = -1.5f;  // 氷の塊の底
constexpr float kIcebergHeight = 4.0f;   // 氷山の高さ

// ペンギン 
constexpr float kPenguinWalkSpeed = 3.0f;   // 陸:よちよち歩き(遅い)
constexpr float kPenguinSwimSpeed = 6.0f;   // 水中:陸の倍

// 餌
constexpr float kFoodSize         = 0.3f;   // 箱の半分の幅
constexpr float kFoodHeight       = 0.6f;
constexpr float kFoodFloat        = 0.4f;   // 氷の上面からどれだけ浮かせるか
constexpr float kFoodPickDistance = 1.2f;   // 取れる距離

// 照明
constexpr float kLampHeight       = 3.0f;   // ペンギンの頭上の電球
constexpr float kLampIntensity    = 12.0f;
constexpr float kSearchHeight     = 4.0f;   // シロクマの頭上のサーチライト
constexpr float kSearchIntensity  = 60.0f;
constexpr float kSearchInnerDeg   = 10.0f;
constexpr float kSearchOuterDeg   = 18.0f;

// 段 → 上面の高さ
inline float LevelTopY(int level) { return kIceBaseTop + level * kStepHeight; }

// マス (x, y) の中心のワールド座標
inline Vector3 CellCenter(int x, int y, float worldY = 0.0f)
{
    return Vector3(x * kCellSize, worldY, y * kCellSize);
}