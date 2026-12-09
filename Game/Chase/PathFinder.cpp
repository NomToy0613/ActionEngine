#include "PathFinder.h"
#include <queue>
#include <algorithm>

namespace {
    bool Inside(const Stage& stage, Cell c)
    {
        return c.x >= 0 && c.x < stage.GetWidth() && c.y >= 0 && c.y < stage.GetHeight();
    }
}

bool CanStep(const Stage& stage, Cell from, Cell to)
{
    if (!Inside(stage, to))           return false;
    if (stage.IsBlocked(to.x, to.y))  return false;

    // 海は -1 なので、海 → 0段 は +1(上れる)、海 → 1段 は +2(上れない)
    const int up = stage.GetLevel(to.x, to.y) - stage.GetLevel(from.x, from.y);
    return up <= 1;
}

std::vector<Cell> FindPath(const Stage& stage, Cell start, Cell goal)
{
    std::vector<Cell> path;
    if (!Inside(stage, start) || !Inside(stage, goal)) return path;

    const int W = stage.GetWidth();
    const int H = stage.GetHeight();
    auto index = [W](Cell c) { return c.y * W + c.x; };

    // cameFrom[i] = そのマスに来る直前のマスの番号(-1 = まだ来ていない)
    std::vector<int> cameFrom(W * H, -1);
    std::queue<Cell> open;

    cameFrom[index(start)] = index(start);
    open.push(start);

    const int dx[4] = { 0, 0, -1, 1 };
    const int dy[4] = { -1, 1, 0, 0 };

    bool found = false;
    while (!open.empty()) {
        const Cell cur = open.front();
        open.pop();

        if (cur.x == goal.x && cur.y == goal.y) { found = true; break; }

        for (int d = 0; d < 4; d++) {
            const Cell next = { cur.x + dx[d], cur.y + dy[d] };
            if (!CanStep(stage, cur, next))      continue;
            if (cameFrom[index(next)] != -1)     continue;   // もう来たマス

            cameFrom[index(next)] = index(cur);
            open.push(next);
        }
    }

    if (!found) return path;

    // goal から start まで、来た道を逆にたどる
    for (int i = index(goal); i != index(start); i = cameFrom[i]) {
        path.push_back({ i % W, i / W });
    }
    std::reverse(path.begin(), path.end());
    return path;
}