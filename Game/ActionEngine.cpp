#include <windows.h>
#include <iostream>
#include "ActionEngine.h"
#include "Application.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "Demo.h" 
#include "Chase.h"
using namespace std;


// デバッグ用コンソールを開く関数
void OpenConsole()
{
    AllocConsole();
    SetConsoleOutputCP(CP_UTF8);
    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONOUT$", "w", stderr);
    freopen_s(&fp, "CONIN$", "r", stdin);
    cout.clear();
}


void GameInitialize()
{
    switch (kGame) {
    case GameKind::Demo:  DemoInitialize();  break;
    case GameKind::Chase: ChaseInitialize(); break;
    }
}

void GameUpdate(float deltaTime)
{
    switch (kGame) {
    case GameKind::Demo:  DemoUpdate(deltaTime);  break;
    case GameKind::Chase: ChaseUpdate(deltaTime); break;
    }
}

void GameRender(Renderer& renderer){
    switch (kGame) {
    case GameKind::Demo:  DemoRender(renderer);  break;
    case GameKind::Chase: ChaseRender(renderer); break;
    }
}

// メイン関数
int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    OpenConsole();
    GameInitialize();

    Application app(hInstance, nCmdShow, WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!app.Initialize()) {
        return FALSE;
    }

    return app.Run();
}