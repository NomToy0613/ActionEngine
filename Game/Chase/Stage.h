#pragma once
#include <vector>
#include "GroundQuery.h"

// マスの座標(x = 横、y = 縦)
struct Cell {
    int x;
    int y;
};

class Stage : public GroundQuery {
private:
    int width  = 0;
    int height = 0;

    std::vector<int>  levels;    // 各マスの段。海 = -1、氷 = 0〜3
    std::vector<bool> blocked;   // 各マスに氷山があるか

    Cell penguinStart   = { 0, 0 };
    Cell polarBearStart = { 0, 0 };
    std::vector<Cell> foods;     // 餌のマス

    int  Index(int x, int y) const { return y * width + x; }
    bool InRange(int x, int y) const { return x >= 0 && x < width && y >= 0 && y < height; }

public:
    // 地図ファイルを読む。失敗したら false
    bool Load(const char* path);

    int  GetWidth()  const { return width; }
    int  GetHeight() const { return height; }

    int  GetLevel(int x, int y) const;    // 段の高さ。範囲の外は -1(海)
    bool IsWater(int x, int y) const;     // 海なら true。範囲の外も true
    bool IsBlocked(int x, int y) const;   // 氷山があれば true

    Cell GetPenguinStart()   const { return penguinStart; }
    Cell GetPolarBearStart() const { return polarBearStart; }
    const std::vector<Cell>& GetFoods() const { return foods; }

    float GetGroundHeight(float x, float z) const override;
    float GetWaterHeight(float x, float z) const override;
    bool  IsBlockedAt(float x, float z) const override;

    void Print() const;   // 確認用:コンソールに地形と配置を出す
};