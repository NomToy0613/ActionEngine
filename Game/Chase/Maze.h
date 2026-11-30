#pragma once
#include <vector>

class Maze {
private:
    int width;
    int height;
    std::vector<int> cells;   // 0: 床, 1: 壁

    // (x, y) のマスが cells の何番目かを返す
    int Index(int x, int y) const { return y * width + x; }

public:
    // 幅と高さが偶数なら1足して奇数にする
    Maze(int w, int h)
        : width(w % 2 == 0 ? w + 1 : w),
          height(h % 2 == 0 ? h + 1 : h),
          cells(width * height, 1) {}

    void Generate(unsigned int seed);   // 穴掘り法で迷路を作る
    bool IsWall(int x, int y) const;    // 壁なら true。範囲の外も true
    void Print() const;                 // コンソールに # と . で表示する(確認用)

    int GetWidth()  const { return width; }
    int GetHeight() const { return height; }
};