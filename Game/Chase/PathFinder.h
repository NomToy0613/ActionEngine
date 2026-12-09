#pragma once
#include <vector>
#include "Stage.h"

// from から to へ1歩で進めるか(上るのは1段まで、氷山は不可)
bool CanStep(const Stage& stage, Cell from, Cell to);

// start から goal までの道(start は含まず、goal まで)。見つからなければ空
std::vector<Cell> FindPath(const Stage& stage, Cell start, Cell goal);