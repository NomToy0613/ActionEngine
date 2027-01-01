#include "Scene.h"
#include <algorithm>

GameObject* Scene::CreateGameObject(const std::string& name)
{
    objects.push_back(std::make_unique<GameObject>(name));
    return objects.back().get();
}

GameObject* Scene::Find(const std::string& name) const
{
    for(const auto& go : objects){
        if(go->name == name)
            return go.get();
    }

    return nullptr;
}

void Scene::Render(Renderer& renderer, const Matrix4x4& matView, const Matrix4x4& matProj, const Vector3& eye) const
{
    renderer.SetView(matView);
    renderer.SetProjection(matProj);
    renderer.SetEye(eye);

    std::vector<const GameObject*> transparents;

    auto draw = [&](const GameObject* go) {
        renderer.SetWorld(go->transform.world());
        renderer.DrawMesh(*go->meshRenderer.mesh, go->meshRenderer.material);
    };

    // 1. 不透明な物を描く。半透明な物は後回し
    for (const auto& go : objects) {
        if (!go->hasMeshRenderer || go->meshRenderer.mesh == nullptr) continue;
        if (go->meshRenderer.material.alpha < 1.0f) {
            transparents.push_back(go.get());
            continue;
        }
        draw(go.get());
    }

    // 2. 半透明な物を、カメラから遠い順に描く
    std::sort(transparents.begin(), transparents.end(),
        [&](const GameObject* a, const GameObject* b) {
            return a->transform.posi.sub(eye).lensq() > b->transform.posi.sub(eye).lensq();
        });
    for (const GameObject* go : transparents) draw(go);
}

void Scene::RenderShadow(Renderer& renderer, const Matrix4x4& lightViewProj) const
{
    if (!renderer.BeginShadowPass(lightViewProj)) return;

    for (const auto& go : objects) {
        if (!go->hasMeshRenderer || go->meshRenderer.mesh == nullptr) continue;
        if (go->meshRenderer.material.alpha < 1.0f) continue;   // 半透明な物は影を落とさない
        renderer.SetWorld(go->transform.world());
        renderer.DrawShadow(*go->meshRenderer.mesh);
    }
    renderer.EndShadowPass();
}