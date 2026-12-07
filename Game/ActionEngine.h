#pragma once

// ウィンドウ／描画バッファの基準サイズ。
// RasterizerがWINDOW_WIDTH/HEIGHTのstatic constexprを持たなくなった（インスタンス化した）ため、
// アプリ全体で共有する定数としてここに置く
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

constexpr float kCellSize   = 3.0f;
constexpr float kWallHeight = 5.0f;

enum class GameKind { Demo, Chase };
constexpr GameKind kGame = GameKind::Demo;