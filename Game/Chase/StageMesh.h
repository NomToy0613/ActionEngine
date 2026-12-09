#pragma once
#include "Mesh.h"

class Stage;   // 中身は使わないので、名前だけ知らせる(前方宣言)

ObjMesh MakeIceMesh(const Stage& stage);       // 氷の足場(上面と、見える側面)
ObjMesh MakeIcebergMesh(const Stage& stage);   // 氷山(今は箱)