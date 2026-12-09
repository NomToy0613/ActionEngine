#include "PolarBear.h"

#include <cmath>
#include <iostream>

#include "GameObject.h"
#include "Quaternion.h"

#include "ChaseConfig.h"
#include "PathFinder.h"

namespace {
    Cell ToCell(const Vector3& p) { return { WorldToCell(p.x), WorldToCell(p.z) }; }

    const char* StateName(PolarBear::State s)
    {
        switch (s) {
        case PolarBear::State::Wander: return "徘徊";
        case PolarBear::State::Chase:  return "追跡";
        case PolarBear::State::Search: return "見失い";
        }
        return "?";
    }
}

void PolarBear::Init(GameObject* obj, const Vector3& startPos)
{
    object = obj;
    controller.position = startPos;
    controller.verticalSpeed = 0.0f;
    if (object) object->transform.posi = startPos;
    controller.grounded = false;
    controller.swimming = false;
    state = State::Wander;
    path.clear();
    repathTimer = lostTimer = 0.0f;
    dashTimer = overheatTimer = dashCooldown = climbTimer = 0.0f;
    forward = Vector3(0.0f, 0.0f, 1.0f);
}

// ---- 状態 ----

void PolarBear::ChangeState(State next)
{
    if (next == state) return;

    // 追跡を始めた瞬間、ダッシュできるならダッシュ
    if (next == State::Chase && state != State::Search &&
        dashCooldown <= 0.0f && overheatTimer <= 0.0f) {
        dashTimer    = kBearDashTime;
        dashCooldown = kBearDashCooldown;
    }
    if (next == State::Search) lostTimer = 0.0f;
    if (next == State::Wander) path.clear();

    std::cout << "シロクマ: " << StateName(state) << " → " << StateName(next) << "\n";
    state = next;
}

float PolarBear::CurrentSpeed() const
{
    if (controller.swimming)  return kBearSwimSpeed;
    if (overheatTimer > 0.0f) return kBearOverheatSpeed;
    if (dashTimer > 0.0f)     return kBearDashSpeed;
    if (state == State::Wander) return kBearWalkSpeed;
    return kBearRunSpeed;
}

// ---- 視界 ----

bool PolarBear::CanSee(const Stage& stage, const Vector3& target) const
{
    // 1. 距離
    Vector3 to(target.x - controller.position.x, 0.0f, target.z - controller.position.z);
    const float dist = std::sqrt(to.lensq());
    if (dist > kBearSightRange) return false;
    if (dist < 0.001f) return true;

    // 2. 角度(正面との内積が cos(半分の角度) 以上なら視野の中)
    const float halfRad = kBearSightAngleDeg * 0.5f * 3.14159265f / 180.0f;
    const Vector3 dir = to.ply(1.0f / dist);
    if (dir.x * forward.x + dir.z * forward.z < std::cos(halfRad)) return false;

    // 3. 間に氷山がないか(0.5ずつ進みながら調べる)
    for (float t = 0.5f; t < dist; t += 0.5f) {
        if (stage.IsBlockedAt(controller.position.x + dir.x * t,
                              controller.position.z + dir.z * t)) return false;
    }
    return true;
}

// ---- 移動 ----

void PolarBear::PickWanderGoal(const Stage& stage)
{
    std::uniform_int_distribution<int> rx(0, stage.GetWidth() - 1);
    std::uniform_int_distribution<int> ry(0, stage.GetHeight() - 1);

    for (int i = 0; i < 50; i++) {
        const Cell c = { rx(rng), ry(rng) };
        if (stage.IsWater(c.x, c.y) || stage.IsBlocked(c.x, c.y)) continue;
        path = FindPath(stage, ToCell(controller.position), c);
        if (!path.empty()) { goal = c; return; }
    }
}

// 道に沿って進む向きを返す(よじ登り中は止まる)
Vector3 PolarBear::FollowPath(float dt, const Stage& stage)
{
    if (path.empty()) return Vector3(0.0f, 0.0f, 0.0f);

    const Cell    next   = path.front();
    const Vector3 center = CellCenter(next.x, next.y);
    Vector3 to(center.x - controller.position.x, 0.0f, center.z - controller.position.z);

    // マスの中心に着いたら次のマスへ
    if (to.lensq() < 0.2f * 0.2f) {
        path.erase(path.begin());
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    const Vector3 dir = to.normalize();

    // よじ登りが必要か(海ではなく、上れる段差より高い)
    if (!stage.IsWater(next.x, next.y)) {
        const float nextTop = LevelTopY(stage.GetLevel(next.x, next.y));
        if (nextTop > controller.position.y + controller.stepUp) {

            // まだ崖のふちまで来ていなければ、普通に近づく
            // (ふちより先は CharacterController が止めてくれる)
            const float edge = kCellSize * 0.5f + 0.3f;
            if (to.lensq() > edge * edge) {
                climbTimer = 0.0f;
                return dir;
            }

            // ふちで待つ
            climbTimer += dt;
            forward = dir;
            if (climbTimer >= kBearClimbTime) {
                // 上の段の、ふちから少し内側に移る
                const float inset = kCellSize * 0.5f - 0.5f;
                controller.position = Vector3(center.x - dir.x * inset,
                                              nextTop,
                                              center.z - dir.z * inset);
                controller.verticalSpeed = 0.0f;
                climbTimer = 0.0f;
            }
            return Vector3(0.0f, 0.0f, 0.0f);
        }
    }
    climbTimer = 0.0f;
    return dir;
}

void PolarBear::Update(float dt, const Stage& stage, const Vector3& penguinPos)
{
    if (object == nullptr) return;

    // --- タイマー ---
    if (dashTimer > 0.0f) {
        dashTimer -= dt;
        if (dashTimer <= 0.0f) overheatTimer = kBearOverheatTime;   // ダッシュの後はオーバーヒート
    } else if (overheatTimer > 0.0f) {
        overheatTimer -= dt;
    }
    if (dashCooldown > 0.0f) dashCooldown -= dt;

    // --- 状態の切り替え ---
    const bool seen = CanSee(stage, penguinPos);
    switch (state) {
    case State::Wander:
        if (seen) ChangeState(State::Chase);
        break;
    case State::Chase:
        if (!seen) ChangeState(State::Search);
        break;
    case State::Search:
        if (seen) {
            ChangeState(State::Chase);
        } else {
            lostTimer += dt;
            if (lostTimer >= kBearLoseTime) ChangeState(State::Wander);
        }
        break;
    }

    // --- 目的地と道 ---
    if (state == State::Wander) {
        if (path.empty()) PickWanderGoal(stage);
    } else {
        // 追跡中と見失って3秒の間は、ペンギンのいるマスへ
        repathTimer -= dt;
        if (repathTimer <= 0.0f || path.empty()) {
            goal = ToCell(penguinPos);
            path = FindPath(stage, ToCell(controller.position), goal);
            repathTimer = kBearRepathInterval;
        }
    }

    // --- 動かす ---
    Vector3 dir = FollowPath(dt, stage);

    // 追いかけていて、もう同じマスにいる(道が空)なら、ペンギンに直接向かう
    if (state != State::Wander && path.empty()) {
        Vector3 to(penguinPos.x - controller.position.x, 0.0f,
                   penguinPos.z - controller.position.z);
        if (to.lensq() > 0.01f) dir = to.normalize();
    }

    controller.Move(dir.ply(CurrentSpeed()), false, dt, stage);

    object->transform.posi = controller.position;
    if (dir.lensq() > 0.0f) forward = dir;
    object->transform.rota = Quaternion::axis(atan2f(forward.x, forward.z), Vector3(0.0f, 1.0f, 0.0f));
}

bool PolarBear::HasCaught(const Vector3& penguinPos) const
{
    const float dx = penguinPos.x - controller.position.x;
    const float dz = penguinPos.z - controller.position.z;
    const float dy = penguinPos.y - controller.position.y;
    return dx * dx + dz * dz < kBearCatchDistance * kBearCatchDistance && std::fabs(dy) < 1.0f;
}