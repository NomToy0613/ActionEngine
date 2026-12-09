#include "Food.h"

#include <cmath>
#include <iostream>

#include "GameObject.h"
#include "Scene.h"
#include "Quaternion.h"

#include "ChaseConfig.h"
#include "Stage.h"

void Food::Init(Scene& scene, const Stage& stage, const ObjMesh* mesh, const Material& material)
{
    items.clear();
    for (const Cell& cell : stage.GetFoods()) {
        GameObject* obj = scene.CreateGameObject("Food");
        obj->meshRenderer.mesh     = mesh;
        obj->meshRenderer.material = material;
        obj->hasMeshRenderer       = true;

        const float top = LevelTopY(stage.GetLevel(cell.x, cell.y));
        items.push_back({ obj, CellCenter(cell.x, cell.y, top + kFoodFloat), false });
    }
    Reset();
}

void Food::Reset()
{
    collected = 0;
    for (Item& item : items) {
        item.taken = false;
        item.object->hasMeshRenderer = true;
        item.object->transform.posi  = item.basePos;
    }
}

void Food::Update(float dt, const Vector3& penguinPos)
{
    time += dt;

    for (size_t i = 0; i < items.size(); i++) {
        Item& item = items[i];
        if (item.taken) continue;

        // 回りながら上下にゆれる(i をずらして、全部が同じ動きにならないように)
        const float phase = time * 3.0f + (float)i;
        Vector3 pos = item.basePos;
        pos.y += 0.15f * std::sin(phase);
        item.object->transform.posi = pos;
        item.object->transform.rota = Quaternion::axis(time * 2.0f + (float)i, Vector3(0.0f, 1.0f, 0.0f));

        // 取れたか(横の距離と高さの差で判定)
        const float dx = penguinPos.x - item.basePos.x;
        const float dz = penguinPos.z - item.basePos.z;
        const float dy = penguinPos.y - (item.basePos.y - kFoodFloat);
        if (dx * dx + dz * dz < kFoodPickDistance * kFoodPickDistance && std::fabs(dy) < 1.0f) {
            item.taken = true;
            item.object->hasMeshRenderer = false;
            collected++;
            std::cout << "餌: " << collected << " / " << GetTotal() << "\n";
        }
    }
}