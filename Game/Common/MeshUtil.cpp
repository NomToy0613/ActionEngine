#include "MeshUtil.h"

// 床（四角形1枚）のメッシュを作る。uvRepeat でテクスチャの繰り返し回数を決める
ObjMesh MakeGroundMesh(float halfSize, float uvRepeat)
{
    ObjMesh mesh;
    const float h = halfSize;
    const float r = uvRepeat;

    // 頂点0：左下手前
    Vertex v0;
    v0.position = Vector3(-h, 0.0f, -h);
    v0.u = 0.0f;  v0.v = 0.0f;
    v0.nx = 0.0f; v0.ny = 1.0f; v0.nz = 0.0f;
    mesh.vertices.push_back(v0);

    // 頂点1
    Vertex v1;
    v1.position = Vector3(-h, 0.0f, h);
    v1.u = 0.0f;  v1.v = r;
    v1.nx = 0.0f; v1.ny = 1.0f; v1.nz = 0.0f;
    mesh.vertices.push_back(v1);

    // 頂点2
    Vertex v2;
    v2.position = Vector3(h, 0.0f, h);
    v2.u = r;  v2.v = r;
    v2.nx = 0.0f; v2.ny = 1.0f; v2.nz = 0.0f;
    mesh.vertices.push_back(v2);

    // 頂点3
    Vertex v3;
    v3.position = Vector3(h, 0.0f, -h);
    v3.u = r;  v3.v = 0.0f;
    v3.nx = 0.0f; v3.ny = 1.0f; v3.nz = 0.0f;
    mesh.vertices.push_back(v3);

    // 三角形2つ分の番号
    mesh.indices = { 0, 1, 2,  0, 2, 3 };

    return mesh;
}