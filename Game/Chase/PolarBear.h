#pragma once
#include <vector>
#include <random>
#include "Vector3.h"
#include "CharacterController.h"
#include "Stage.h"

class GameObject;

class PolarBear {
public:
    enum class State { Wander, Chase, Search };

    void Init(GameObject* obj, const Vector3& startPos);
    void Update(float dt, const Stage& stage, const Vector3& penguinPos);

    bool    HasCaught(const Vector3& penguinPos) const;
    State   GetState()    const { return state; }
    Vector3 GetPosition() const { return controller.position; }

private:
    GameObject*         object = nullptr;
    CharacterController controller;
    Vector3             forward = Vector3(0.0f, 0.0f, 1.0f);   // 向いている方向(視界に使う)

    State state = State::Wander;

    std::vector<Cell> path;          // これから進むマス
    Cell  goal = { 0, 0 };
    float repathTimer = 0.0f;
    float lostTimer   = 0.0f;

    float dashTimer     = 0.0f;
    float overheatTimer = 0.0f;
    float dashCooldown  = 0.0f;
    float climbTimer    = 0.0f;

    std::mt19937 rng{ 2026 };

    bool  CanSee(const Stage& stage, const Vector3& target) const;
    void  ChangeState(State next);
    void  PickWanderGoal(const Stage& stage);
    float CurrentSpeed() const;
    Vector3 FollowPath(float dt, const Stage& stage);
};