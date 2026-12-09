#include "CharacterController.h"
#include "GroundQuery.h"
#include <algorithm>

// (x, z) に入れるか:氷山ではなく、今の足元から上れる高さなら入れる
bool CharacterController::CanEnter(float x, float z, const GroundQuery& ground) const
{
    if (ground.IsBlockedAt(x, z)) return false;
    return ground.GetGroundHeight(x, z) <= position.y + stepUp;
}

void CharacterController::Move(const Vector3& horizontalVelocity, bool jump, float dt, const GroundQuery& ground)
{
    // --- 1. 横に動く(x と z を別々に試す) ---
    const float tryX = position.x + horizontalVelocity.x * dt;
    if (CanEnter(tryX, position.z, ground)) position.x = tryX;

    const float tryZ = position.z + horizontalVelocity.z * dt;
    if (CanEnter(position.x, tryZ, ground)) position.z = tryZ;

    // --- 2. 今いる場所の、地面と泳ぐ高さ ---
    const float groundY = ground.GetGroundHeight(position.x, position.z);
    const float waterY  = ground.GetWaterHeight(position.x, position.z);
    const float floatY  = (waterY > GroundQuery::kNone) ? waterY - swimDepth : GroundQuery::kNone;

    // 支えてくれる高さ:地面と、水に浮く高さの高いほう
    const float supportY = std::max(groundY, floatY);

    // --- 3. ジャンプ(立っているか、泳いでいるときだけ) ---
    if (jump && (grounded || swimming)) {
        verticalSpeed = jumpSpeed;
    }

    // --- 4. 重力で落ちる ---
    verticalSpeed -= gravity * dt;
    position.y    += verticalSpeed * dt;

    // --- 5. 着地・着水 ---
    if (position.y <= supportY) {
        position.y = supportY;
        if (verticalSpeed < 0.0f) verticalSpeed = 0.0f;

        // 地面のほうが高ければ立っている、水に浮く高さのほうが高ければ泳いでいる
        grounded = (groundY >= floatY);
        swimming = !grounded;
    } else {
        grounded = false;
        swimming = false;
    }
}