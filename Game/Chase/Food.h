#pragma once
#include <vector>
#include "Vector3.h"
#include "Renderer.h"   // Material

class GameObject;
class Scene;
class Stage;

class Food {
public:
    // 地図の F の場所に餌を置く。メッシュは全部の餌で共通
    void Init(Scene& scene, const Stage& stage, const ObjMesh* mesh, const Material& material);

    void Reset();                                       // 全部置き直す
    void Update(float dt, const Vector3& penguinPos);   // 回す・ゆらす・取る

    int  GetCollected()  const { return collected; }
    int  GetTotal()      const { return (int)items.size(); }
    bool AllCollected()  const { return !items.empty() && collected == GetTotal(); }

private:
    struct Item {
        GameObject* object;
        Vector3     basePos;   // ゆれの中心
        bool        taken;
    };
    std::vector<Item> items;
    int   collected = 0;
    float time      = 0.0f;
};