#pragma once

// エンジン利用者が扱うキー識別子。
// Win32のVKコードを直接使わせず抽象化することで、将来的に
// 別プラットフォームへ移植する際もゲームロジック側のコードを変えずに済む
enum class KeyCode {
    W, A, S, D, C,
    Space,
    Shift,
    Escape,
    Tab,
    LeftMouseButton,
    RightMouseButton,
    Count            // キーの数(配列の大きさに使う。キーではない)
};

class Input {
private:
    static constexpr int kKeyCount = (int)KeyCode::Count;
    static bool current[kKeyCount];    // 今のフレームで押されているか
    static bool previous[kKeyCount];   // 前のフレームで押されていたか
    static float wheelDelta;           // このフレームに回した量(ノッチ数)

public:
    static void Update();                    // フレームの最初に1回呼ぶ
    static bool GetKey(KeyCode key);         // 押されている間 true
    static bool GetKeyDown(KeyCode key);     // 押した瞬間のフレームだけ true

    static void AddWheel(float notches);     // WndProc から呼んで、量を足す
    static float GetWheel();                 // GameUpdate から呼んで、量を読む
    static void ResetWheel();                // フレームの最後に 0 に戻す
};