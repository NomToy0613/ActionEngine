#include "Maze.h"
#include <random>      
#include <algorithm>   
#include <iostream>    
using namespace std;

bool Maze::IsWall(int x, int y) const {
    if(x < 0 || x >= width || y < 0 || y >= height)
        return true;

    if(cells[Index(x, y)] == 1){
        return true;
    }else{
        return false;
    }
}

void Maze::Print() const {
    for(int i = 0; i < height; i++){
        for(int j = 0; j < width; j++){
            if(IsWall(j, i) == true){
                cout << '#';
            }else{
                cout << '.';
            }
        }
        cout << endl;
    }
}

void Maze::Generate(unsigned int seed) {
    // 準備
    std::mt19937 rng(seed);
    cells.assign(width * height, 1);

    vector dx   = { 0, 0, -1, 1 };                
    vector dy   = { -1, 1, 0, 0 };
    vector dirs = { 0, 1, 2, 3 };

    vector<std::pair<int, int>> stack;                     

    // 開始地点
    cells[Index(1, 1)] = 0;
    stack.push_back({1, 1});

    // 掘る
    while(!stack.empty()){
        int cx = stack.back().first;
        int cy = stack.back().second;

        shuffle(dirs.begin(), dirs.end(), rng);
        bool dug = false;

        for(int i = 0; i < 4; i++){
            int d  = dirs[i];
            int nx = cx + dx[d] * 2;
            int ny = cy + dy[d] * 2;

            if(nx < 1 || nx > width - 2 || ny < 1 || ny > height - 2) 
                continue;

            if(cells[Index(nx, ny)] == 0)
                continue;  

            cells[Index(cx + dx[d], cy + dy[d])] = 0;   
            cells[Index(nx, ny)] = 0;
            stack.push_back({nx, ny});
            dug = true;
            break;
        }

        if(dug == false)
            stack.pop_back();
    }
}