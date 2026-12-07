#pragma once

// ウィンドウ／描画バッファの基準サイズ。
// RasterizerがWINDOW_WIDTH/HEIGHTのstatic constexprを持たなくなった（インスタンス化した）ため、
// アプリ全体で共有する定数としてここに置く
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

enum class GameKind { Demo, Chase };
constexpr GameKind kGame = GameKind::Chase;