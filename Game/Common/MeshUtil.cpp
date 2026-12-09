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

void AddQuad(ObjMesh& mesh,
             const Vector3& bl, const Vector3& tl,
             const Vector3& tr, const Vector3& br,
             float nx, float ny, float nz)
{
    const int start = (int)mesh.vertices.size();

    const Vector3 pos[4] = { bl, tl, tr, br };
    const float   us[4]  = { 0.0f, 0.0f, 1.0f, 1.0f };
    const float   vs[4]  = { 0.0f, 1.0f, 1.0f, 0.0f };

    for (int i = 0; i < 4; i++) {
        Vertex v;
        v.position = pos[i];
        v.u = us[i];  v.v = vs[i];
        v.nx = nx;    v.ny = ny;    v.nz = nz;
        mesh.vertices.push_back(v);
    }

    mesh.indices.push_back(start + 0);
    mesh.indices.push_back(start + 1);
    mesh.indices.push_back(start + 2);
    mesh.indices.push_back(start + 0);
    mesh.indices.push_back(start + 2);
    mesh.indices.push_back(start + 3);
}

ObjMesh MakeBoxMesh(float halfSize, float height)
{
    ObjMesh mesh;
    const float h = halfSize;
    const float t = height;

    // -z 向き
    AddQuad(mesh, Vector3(-h, 0, -h), Vector3(-h, t, -h), Vector3( h, t, -h), Vector3( h, 0, -h),  0, 0, -1);
    // +z 向き
    AddQuad(mesh, Vector3( h, 0,  h), Vector3( h, t,  h), Vector3(-h, t,  h), Vector3(-h, 0,  h),  0, 0,  1);
    // -x 向き
    AddQuad(mesh, Vector3(-h, 0,  h), Vector3(-h, t,  h), Vector3(-h, t, -h), Vector3(-h, 0, -h), -1, 0,  0);
    // +x 向き
    AddQuad(mesh, Vector3( h, 0, -h), Vector3( h, t, -h), Vector3( h, t,  h), Vector3( h, 0,  h),  1, 0,  0);
    // 上面
    AddQuad(mesh, Vector3(-h, t, -h), Vector3(-h, t,  h), Vector3( h, t,  h), Vector3( h, t, -h),  0, 1,  0);
    return mesh;
}