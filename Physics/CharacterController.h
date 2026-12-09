#pragma once
#include "Vector3.h"

class GroundQuery;

// 重力・ジャンプ・段差・泳ぎを扱う、キャラクターの移動の部品
class CharacterController {
public:
    Vector3 position;              // 足元の位置
    float   verticalSpeed = 0.0f;  // 上下の速さ(上がプラス)
    bool    grounded = false;      // 地面に立っているか
    bool    swimming = false;      // 泳いでいるか

    // 調整する値
    float gravity   = 20.0f;   // 重力の強さ
    float jumpSpeed = 8.0f;    // ジャンプの初速
    float stepUp    = 0.2f;    // ジャンプしなくても上れる段差
    float swimDepth = 0.9f;    // 泳いでいるとき、足元が水面からどれだけ下か

    // horizontalVelocity:このフレームに進みたい横の速度(y は無視する)
    void Move(const Vector3& horizontalVelocity, bool jump, float dt, const GroundQuery& ground);

private:
    bool CanEnter(float x, float z, const GroundQuery& ground) const;
};