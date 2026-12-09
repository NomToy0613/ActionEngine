#pragma once
#include "Mesh.h"
#include "Vector3.h"

ObjMesh MakeGroundMesh(float halfSize, float uvRepeat);

// 四角形を1枚足す。面の正面から見て 左下 → 左上 → 右上 → 右下(時計回り)の順に渡す
void AddQuad(ObjMesh& mesh, const Vector3& bl, const Vector3& tl, const Vector3& tr, const Vector3& br, float nx, float ny, float nz);

// 底の中心が原点の箱(側面4枚+上面)。halfSize = 半分の幅
ObjMesh MakeBoxMesh(float halfSize, float height);