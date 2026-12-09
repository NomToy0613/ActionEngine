#pragma once

// キャラクターの足元を調べるための窓口。
// エンジンはステージの作りを知らないので、ゲーム側がこれを実装して答える
class GroundQuery {
public:
    static constexpr float kNone = -1.0e9f;   // 「ない」ことを表す十分低い値

    virtual ~GroundQuery() = default;

    // 位置 (x, z) で立てる地面の高さ。立てる地面がなければ kNone
    virtual float GetGroundHeight(float x, float z) const = 0;

    // 位置 (x, z) の水面の高さ。水がなければ kNone
    virtual float GetWaterHeight(float x, float z) const = 0;

    // 位置 (x, z) に入れないなら true(氷山など)
    virtual bool IsBlockedAt(float x, float z) const = 0;
};