#include "StageMesh.h"
#include "Stage.h"
#include "ChaseConfig.h"
#include "MeshUtil.h"

namespace {
    // 隣のマスの上面の高さ。海なら氷の底の高さを返す
    // (= 海に面した側は、底まで側面を作る)
    float NeighborTop(const Stage& stage, int x, int y)
    {
        if (stage.IsWater(x, y)) return kIceBottomY;
        return LevelTopY(stage.GetLevel(x, y));
    }

    // 中心 (cx, cz)、半分の幅 h の箱の側面を、高さ yb から yt まで作る。
    // 4方向それぞれ、作るかどうかを need で決める(順番:-z, +z, -x, +x)
    void AddBoxSides(ObjMesh& mesh, float cx, float cz, float h,
                     const float yb[4], float yt, const bool need[4])
    {
        // -z 向き
        if (need[0]) AddQuad(mesh,
            Vector3(cx - h, yb[0], cz - h), Vector3(cx - h, yt, cz - h),
            Vector3(cx + h, yt,    cz - h), Vector3(cx + h, yb[0], cz - h),
            0.0f, 0.0f, -1.0f);
        // +z 向き
        if (need[1]) AddQuad(mesh,
            Vector3(cx + h, yb[1], cz + h), Vector3(cx + h, yt, cz + h),
            Vector3(cx - h, yt,    cz + h), Vector3(cx - h, yb[1], cz + h),
            0.0f, 0.0f, 1.0f);
        // -x 向き
        if (need[2]) AddQuad(mesh,
            Vector3(cx - h, yb[2], cz + h), Vector3(cx - h, yt, cz + h),
            Vector3(cx - h, yt,    cz - h), Vector3(cx - h, yb[2], cz - h),
            -1.0f, 0.0f, 0.0f);
        // +x 向き
        if (need[3]) AddQuad(mesh,
            Vector3(cx + h, yb[3], cz - h), Vector3(cx + h, yt, cz - h),
            Vector3(cx + h, yt,    cz + h), Vector3(cx + h, yb[3], cz + h),
            1.0f, 0.0f, 0.0f);
    }

    // 上向きの面
    void AddTop(ObjMesh& mesh, float cx, float cz, float h, float y)
    {
        AddQuad(mesh,
            Vector3(cx - h, y, cz - h), Vector3(cx - h, y, cz + h),
            Vector3(cx + h, y, cz + h), Vector3(cx + h, y, cz - h),
            0.0f, 1.0f, 0.0f);
    }
}

ObjMesh MakeIceMesh(const Stage& stage)
{
    ObjMesh mesh;
    const float h = kCellSize / 2.0f;

    for (int y = 0; y < stage.GetHeight(); y++) {
        for (int x = 0; x < stage.GetWidth(); x++) {
            if (stage.IsWater(x, y)) continue;

            const Vector3 c   = CellCenter(x, y);
            const float   top = LevelTopY(stage.GetLevel(x, y));

            AddTop(mesh, c.x, c.z, h, top);

            // 隣の上面の高さ(-z, +z, -x, +x の順)
            const float nb[4] = {
                NeighborTop(stage, x, y - 1),
                NeighborTop(stage, x, y + 1),
                NeighborTop(stage, x - 1, y),
                NeighborTop(stage, x + 1, y),
            };
            // 隣のほうが低い向きだけ、側面を作る
            const bool need[4] = { nb[0] < top, nb[1] < top, nb[2] < top, nb[3] < top };

            AddBoxSides(mesh, c.x, c.z, h, nb, top, need);
        }
    }
    return mesh;
}

ObjMesh MakeIcebergMesh(const Stage& stage)
{
    ObjMesh mesh;
    const float h = kCellSize * 0.35f;   // マスより少し細く

    for (int y = 0; y < stage.GetHeight(); y++) {
        for (int x = 0; x < stage.GetWidth(); x++) {
            if (!stage.IsBlocked(x, y)) continue;

            const Vector3 c    = CellCenter(x, y);
            const float   base = LevelTopY(stage.GetLevel(x, y));
            const float   top  = base + kIcebergHeight;

            const float yb[4]   = { base, base, base, base };
            const bool  need[4] = { true, true, true, true };

            AddBoxSides(mesh, c.x, c.z, h, yb, top, need);
            AddTop(mesh, c.x, c.z, h, top);
        }
    }
    return mesh;
}