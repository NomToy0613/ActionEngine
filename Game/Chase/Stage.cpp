#include "Stage.h"
#include <fstream>
#include <string>
#include <iostream>
#include "ChaseConfig.h"
using namespace std;

bool Stage::Load(const char* path)
{
    // --- 1. ファイルを開いて、行を2つのグループに分ける ---
    ifstream fin(path);
    if (!fin) {
        cout << "[警告] " << path << " を開けません\n";
        return false;
    }

    vector<string> terrainLines;   // 地形の行
    vector<string> placeLines;     // 配置の行
    string line;
    bool afterBlank = false;
    bool firstLine  = true;

    while (getline(fin, line)) {
        // Windowsの改行(\r\n)の \r を取り除く
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // 1行目の先頭の BOM を取り除く
        if (firstLine && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        firstLine = false;

        // 空行:地形を読み終えたあとの空行なら、ここから配置
        if (line.empty()) {
            if (!terrainLines.empty()) afterBlank = true;
            continue;
        }

        if (afterBlank) placeLines.push_back(line);
        else            terrainLines.push_back(line);
    }

    // --- 2. 大きさを決めて、配列を作り直す ---
    height = (int)terrainLines.size();
    width  = height > 0 ? (int)terrainLines[0].size() : 0;
    if (width == 0 || height == 0) {
        cout << "[警告] " << path << " に地形がありません\n";
        return false;
    }

    levels.assign(width * height, -1);
    blocked.assign(width * height, false);
    foods.clear();

    // --- 3. 地形を読む ---
    for (int y = 0; y < height; y++) {
        if ((int)terrainLines[y].size() != width) {
            cout << "[警告] 地形の " << y << " 行目の幅が違います\n";
            return false;
        }
        for (int x = 0; x < width; x++) {
            char c = terrainLines[y][x];
            if ('0' <= c && c <= '3') {
                levels[Index(x, y)] = c - '0';
            } else if (c == '~') {
                levels[Index(x, y)] = -1;
            } else {
                cout << "[警告] 地形に知らない文字 '" << c << "' (" << x << ", " << y << ") 海として扱います\n";
                levels[Index(x, y)] = -1;
            }
        }
    }

    // --- 4. 配置を読む ---
    if ((int)placeLines.size() != height) {
        cout << "[警告] 配置の行数(" << placeLines.size() << ")が地形(" << height << ")と違います\n";
        return false;
    }

    bool foundP = false;
    bool foundB = false;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width && x < (int)placeLines[y].size(); x++) {
            char c = placeLines[y][x];
            if (c == '.') continue;

            switch (c) {
            case 'P': penguinStart   = { x, y }; foundP = true; break;
            case 'B': polarBearStart = { x, y }; foundB = true; break;
            case 'F': foods.push_back({ x, y });                break;
            case 'M': blocked[Index(x, y)] = true;              break;
            default:
                cout << "[警告] 配置に知らない文字 '" << c << "' (" << x << ", " << y << ")\n";
                continue;
            }

            if (IsWater(x, y)) {
                cout << "[警告] '" << c << "' が海の上に置かれています (" << x << ", " << y << ")\n";
            }
        }
    }

    if (!foundP || !foundB) {
        cout << "[警告] ペンギン(P)かシロクマ(B)のスタートがありません\n";
        return false;
    }
    return true;
}

int Stage::GetLevel(int x, int y) const
{
    if (!InRange(x, y)) return -1;   // 範囲の外は海
    return levels[Index(x, y)];
}

bool Stage::IsWater(int x, int y) const {return GetLevel(x, y) < 0;}

bool Stage::IsBlocked(int x, int y) const
{
    if (!InRange(x, y)) return false;   // 範囲の外は海なので、氷山はない
    return blocked[Index(x, y)];
}

float Stage::GetGroundHeight(float x, float z) const
{
    const int cx = WorldToCell(x);
    const int cy = WorldToCell(z);
    if (IsWater(cx, cy)) return GroundQuery::kNone;   // 海には立てない
    return LevelTopY(GetLevel(cx, cy));
}

float Stage::GetWaterHeight(float x, float z) const
{
    (void)x; (void)z;   // 使わない引数(警告を消すため)
    return kWaterY;     // ステージの外も含めて、どこにでも海がある
}

bool Stage::IsBlockedAt(float x, float z) const {return IsBlocked(WorldToCell(x), WorldToCell(z));}

void Stage::Print() const
{
    cout << "ステージ " << width << "×" << height << endl;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (penguinStart.x == x && penguinStart.y == y)        cout << 'P';
            else if (polarBearStart.x == x && polarBearStart.y == y) cout << 'B';
            else if (IsBlocked(x, y))                               cout << 'M';
            else if (IsWater(x, y))                                 cout << '~';
            else                                                    cout << GetLevel(x, y);
        }
        cout << endl;
    }
    cout << "餌: " << foods.size() << "個" << endl;
}