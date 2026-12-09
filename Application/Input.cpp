#include "Input.h"
#include <windows.h>

namespace {
    // KeyCode -> Win32 仮想キーコードへの変換
    // 未対応のKeyCodeが来た場合は0を返し、呼び出し側でfalse扱いにする
    int ToVK(KeyCode key)
    {
        switch (key) {
        case KeyCode::W:                return 'W';
        case KeyCode::A:                return 'A';
        case KeyCode::S:                return 'S';
        case KeyCode::D:                return 'D';
        case KeyCode::C:                return 'C';
        case KeyCode::Space:            return VK_SPACE;
        case KeyCode::Shift:            return VK_SHIFT;
        case KeyCode::Escape:           return VK_ESCAPE;
        case KeyCode::Tab:              return VK_TAB;
        case KeyCode::LeftMouseButton:  return VK_LBUTTON;
        case KeyCode::RightMouseButton: return VK_RBUTTON;
        default:                        return 0;
        }
    }
}

bool  Input::current[Input::kKeyCount]  = {};
bool  Input::previous[Input::kKeyCount] = {};
float Input::wheelDelta = 0.0f;

void Input::Update()
{
    for (int i = 0; i < kKeyCount; i++) {
        previous[i] = current[i];

        int vk = ToVK((KeyCode)i);
        // 最上位ビットが立っていれば押下中
        current[i] = (vk != 0) && ((GetAsyncKeyState(vk) & 0x8000) != 0);
    }
}

bool Input::GetKey(KeyCode key)
{
    return current[(int)key];
}

bool Input::GetKeyDown(KeyCode key)
{
    return current[(int)key] && !previous[(int)key];
}

void Input::AddWheel(float notches)
{
    wheelDelta += notches;
}

float Input::GetWheel()
{
    return wheelDelta;
}

void Input::ResetWheel()
{
    wheelDelta = 0.0f;
}