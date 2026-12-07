#pragma once

#include <algorithm>
#include "../lib/raylib.h"

enum class MenuAction {
    None = 0,
    Play = 1,
    Settings = 2
};

inline Rectangle GetMenuPanel(int screenWidth = 696, int screenHeight = 696) {
    float panelW = std::min(420.0f, static_cast<float>(screenWidth) - 40.0f);
    float panelH = std::min(360.0f, static_cast<float>(screenHeight) - 40.0f);
    float panelX = (static_cast<float>(screenWidth) - panelW) * 0.5f;
    float panelY = (static_cast<float>(screenHeight) - panelH) * 0.5f;
    return {panelX, panelY, panelW, panelH};
}

inline Rectangle GetPlayButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetMenuPanel(screenWidth, screenHeight);
    float btnWidth = 200.0f;
    float btnHeight = 52.0f;
    float centerX = (static_cast<float>(screenWidth) - btnWidth) * 0.5f;
    float centerY = panel.y + 224.0f;
    return {centerX, centerY, btnWidth, btnHeight};
}

inline Rectangle GetSettingsButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetMenuPanel(screenWidth, screenHeight);
    float btnWidth = 200.0f;
    float btnHeight = 38.0f;
    float centerX = (static_cast<float>(screenWidth) - btnWidth) * 0.5f;
    float centerY = panel.y + 290.0f;
    return {centerX, centerY, btnWidth, btnHeight};
}

inline Rectangle GetModeButton(int index, int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetMenuPanel(screenWidth, screenHeight);
    float marginX = 36.0f;
    float gap = 14.0f;
    float btnWidth = (panel.width - 2.0f * marginX - gap) * 0.5f;
    float btnHeight = 42.0f;
    float btnX = panel.x + marginX + static_cast<float>(index) * (btnWidth + gap);
    float btnY = panel.y + 100.0f;
    return {btnX, btnY, btnWidth, btnHeight};
}

inline Rectangle GetBotLevelButton(int index, int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetMenuPanel(screenWidth, screenHeight);
    float marginX = 26.0f;
    float gap = 8.0f;
    float btnWidth = (panel.width - 2.0f * marginX - 3.0f * gap) * 0.25f;
    float btnHeight = 36.0f;
    float btnX = panel.x + marginX + static_cast<float>(index) * (btnWidth + gap);
    float btnY = panel.y + 156.0f;
    return {btnX, btnY, btnWidth, btnHeight};
}

inline bool IsPlayButtonClicked(Vector2 mouse, Rectangle button) {
    return CheckCollisionPointRec(mouse, button);
}

inline MenuAction HandleMenuClick(Vector2 mouse, int screenWidth, int screenHeight, int& gameMode, int& lastBotMode) {
    if (CheckCollisionPointRec(mouse, GetModeButton(0, screenWidth, screenHeight))) {
        gameMode = 0;
        return MenuAction::None;
    }
    if (CheckCollisionPointRec(mouse, GetModeButton(1, screenWidth, screenHeight))) {
        if (gameMode == 0) {
            gameMode = (lastBotMode >= 1 && lastBotMode <= 4) ? lastBotMode : 2;
        }
        return MenuAction::None;
    }
    if (gameMode > 0) {
        for (int i = 0; i < 4; ++i) {
            if (CheckCollisionPointRec(mouse, GetBotLevelButton(i, screenWidth, screenHeight))) {
                gameMode = i + 1;
                lastBotMode = gameMode;
                return MenuAction::None;
            }
        }
    }
    if (IsPlayButtonClicked(mouse, GetPlayButton(screenWidth, screenHeight))) {
        return MenuAction::Play;
    }
    if (CheckCollisionPointRec(mouse, GetSettingsButton(screenWidth, screenHeight))) {
        return MenuAction::Settings;
    }
    return MenuAction::None;
}

inline void DrawMenuOptionButton(Rectangle rect, const char* label, int fontSize, bool selected, bool hovered, Color lineDarkColor) {
    if (selected) {
        Rectangle shadow = {rect.x + 2.0f, rect.y + 2.0f, rect.width, rect.height};
        DrawRectangleRounded(shadow, 0.30f, 8, ColorAlpha(BLACK, 0.28f));

        Color fill = hovered ? Color{65, 45, 30, 255} : Color{45, 32, 22, 255};
        DrawRectangleRounded(rect, 0.30f, 8, fill);
        DrawRectangleRoundedLinesEx(rect, 0.30f, 8, 2.0f, Color{250, 215, 140, 255});
    } else {
        Color fill = hovered ? ColorAlpha(lineDarkColor, 0.25f) : ColorAlpha(lineDarkColor, 0.12f);
        Color border = hovered ? lineDarkColor : ColorAlpha(lineDarkColor, 0.55f);
        DrawRectangleRounded(rect, 0.30f, 8, fill);
        DrawRectangleRoundedLinesEx(rect, 0.30f, 8, 1.5f, border);
    }

    int textWidth = MeasureText(label, fontSize);
    int textX = static_cast<int>(rect.x + (rect.width - textWidth) * 0.5f);
    int textY = static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f);
    if (selected) {
        DrawText(label, textX + 1, textY + 1, fontSize, ColorAlpha(BLACK, 0.45f));
        DrawText(label, textX, textY, fontSize, WHITE);
    } else {
        DrawText(label, textX, textY, fontSize, lineDarkColor);
    }
}

inline void DrawMenu(Vector2 mousePosition, int screenWidth = 696, int screenHeight = 696, int selectedMode = 0) {
    const Rectangle boardRect = GetMenuPanel(screenWidth, screenHeight);
    const Rectangle playButton = GetPlayButton(screenWidth, screenHeight);
    const Rectangle settingsButton = GetSettingsButton(screenWidth, screenHeight);
    const Rectangle pvpButton = GetModeButton(0, screenWidth, screenHeight);
    const Rectangle botButton = GetModeButton(1, screenWidth, screenHeight);

    const bool isPlayHovered = CheckCollisionPointRec(mousePosition, playButton);
    const bool isSettingsHovered = CheckCollisionPointRec(mousePosition, settingsButton);
    const bool isPvpHovered = CheckCollisionPointRec(mousePosition, pvpButton);
    const bool isBotHovered = CheckCollisionPointRec(mousePosition, botButton);
    bool anyHovered = isPlayHovered || isSettingsHovered || isPvpHovered || isBotHovered;

    Rectangle levelButtons[4];
    bool levelHovered[4] = {false, false, false, false};
    if (selectedMode > 0) {
        for (int i = 0; i < 4; ++i) {
            levelButtons[i] = GetBotLevelButton(i, screenWidth, screenHeight);
            levelHovered[i] = CheckCollisionPointRec(mousePosition, levelButtons[i]);
            anyHovered = anyHovered || levelHovered[i];
        }
    }

    SetMouseCursor(anyHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    // Deep warm charcoal background (harmonizes with dark board line theme)
    ClearBackground({32, 28, 25, 255});

    // Board theme colors matching Board/board.hpp
    const Color woodColor = {220, 179, 92, 255};
    const Color lineDarkColor = {50, 35, 20, 255};
    const Color blackStoneColor = {25, 25, 25, 255};
    const Color whiteStoneColor = {245, 245, 245, 255};

    float panelW = boardRect.width;
    float panelH = boardRect.height;
    float panelX = boardRect.x;
    float panelY = boardRect.y;

    // Board drop shadow
    DrawRectangleRec({boardRect.x + 6.0f, boardRect.y + 6.0f, boardRect.width, boardRect.height}, ColorAlpha(BLACK, 0.35f));

    // Wooden board base
    DrawRectangleRec(boardRect, woodColor);
    DrawRectangleLinesEx(boardRect, 3.0f, lineDarkColor);

    // Decorative inner grid lines on the wooden board
    float gridMarginX = 35.0f;
    float gridMarginY = 30.0f;
    float gridW = panelW - 2.0f * gridMarginX;
    float gridH = panelH - 2.0f * gridMarginY;
    int gridCols = 6;
    int gridRows = 5;
    float stepX = gridW / (gridCols - 1);
    float stepY = gridH / (gridRows - 1);
    Color faintLineColor = ColorAlpha(lineDarkColor, 0.22f);

    for (int r = 0; r < gridRows; ++r) {
        float y = panelY + gridMarginY + r * stepY;
        DrawLineEx({panelX + gridMarginX, y}, {panelX + panelW - gridMarginX, y}, 1.0f, faintLineColor);
    }
    for (int c = 0; c < gridCols; ++c) {
        float x = panelX + gridMarginX + c * stepX;
        DrawLineEx({x, panelY + gridMarginY}, {x, panelY + panelH - gridMarginY}, 1.0f, faintLineColor);
    }

    // Star points on the decorative board
    Color starPointColor = ColorAlpha(lineDarkColor, 0.45f);
    DrawCircleV({panelX + gridMarginX + 1 * stepX, panelY + gridMarginY + 1 * stepY}, 2.5f, starPointColor);
    DrawCircleV({panelX + gridMarginX + 4 * stepX, panelY + gridMarginY + 1 * stepY}, 2.5f, starPointColor);
    DrawCircleV({panelX + gridMarginX + 1 * stepX, panelY + gridMarginY + 3 * stepY}, 2.5f, starPointColor);
    DrawCircleV({panelX + gridMarginX + 4 * stepX, panelY + gridMarginY + 3 * stepY}, 2.5f, starPointColor);

    // Title: GO GAME
    const char* title = "GO GAME";
    int fontSize = 48;
    int titleWidth = MeasureText(title, fontSize);
    int titleX = (screenWidth - titleWidth) / 2;
    int titleY = static_cast<int>(panelY + 26.0f);

    // Title shadow and text using board line color
    DrawText(title, titleX + 2, titleY + 2, fontSize, ColorAlpha(woodColor, 0.4f));
    DrawText(title, titleX, titleY, fontSize, lineDarkColor);

    // Decorative Black & White stones flanking the title
    float stoneRadius = 18.0f;
    float stoneCenterY = static_cast<float>(titleY) + fontSize * 0.5f;

    // Black Stone (left)
    Vector2 blackPos = {static_cast<float>(titleX - 38), stoneCenterY};
    DrawCircle(static_cast<int>(blackPos.x + 2.0f), static_cast<int>(blackPos.y + 2.0f), stoneRadius, ColorAlpha(BLACK, 0.30f));
    DrawCircleV(blackPos, stoneRadius, blackStoneColor);
    DrawCircleLines(static_cast<int>(blackPos.x), static_cast<int>(blackPos.y), stoneRadius, {60, 60, 60, 255});
    DrawCircleV({blackPos.x - 5.0f, blackPos.y - 5.0f}, 3.0f, ColorAlpha(WHITE, 0.15f));

    // White Stone (right)
    Vector2 whitePos = {static_cast<float>(titleX + titleWidth + 38), stoneCenterY};
    DrawCircle(static_cast<int>(whitePos.x + 2.0f), static_cast<int>(whitePos.y + 2.0f), stoneRadius, ColorAlpha(BLACK, 0.25f));
    DrawCircleV(whitePos, stoneRadius, whiteStoneColor);
    DrawCircleLines(static_cast<int>(whitePos.x), static_cast<int>(whitePos.y), stoneRadius, {200, 200, 200, 255});
    DrawCircleV({whitePos.x - 5.0f, whitePos.y - 5.0f}, 4.0f, ColorAlpha(WHITE, 0.65f));

    // Mode Selector (PvP / VS BOT)
    DrawMenuOptionButton(pvpButton, "PvP", 20, selectedMode == 0, isPvpHovered, lineDarkColor);
    DrawMenuOptionButton(botButton, "VS BOT", 20, selectedMode > 0, isBotHovered, lineDarkColor);

    // Bot Difficulty Selector (visible when VS BOT is selected)
    if (selectedMode > 0) {
        const char* levelNames[] = {"Easy", "Medium", "Hard", "Adaptive"};
        int levelFontSize = (panelW < 390.0f) ? 13 : 15;
        for (int i = 0; i < 4; ++i) {
            DrawMenuOptionButton(levelButtons[i], levelNames[i], levelFontSize, selectedMode == i + 1, levelHovered[i], lineDarkColor);
        }
    }

    // Play Button (styled like a polished dark wood / lacquer piece)
    Rectangle btnShadow = {playButton.x + 3.0f, playButton.y + 3.0f, playButton.width, playButton.height};
    DrawRectangleRounded(btnShadow, 0.30f, 8, ColorAlpha(BLACK, 0.30f));

    Color btnColor = isPlayHovered ? Color{65, 45, 30, 255} : Color{45, 32, 22, 255};
    Color btnBorderColor = isPlayHovered ? Color{250, 215, 140, 255} : Color{180, 140, 70, 255};

    DrawRectangleRounded(playButton, 0.30f, 8, btnColor);
    DrawRectangleRoundedLinesEx(playButton, 0.30f, 8, 2.0f, btnBorderColor);

    // Text: PLAY (exact original text, no extra letters)
    const char* playText = "PLAY";
    int playFontSize = 28;
    int playTextWidth = MeasureText(playText, playFontSize);
    int playX = static_cast<int>(playButton.x + (playButton.width - playTextWidth) * 0.5f);
    int playY = static_cast<int>(playButton.y + (playButton.height - playFontSize) * 0.5f);

    DrawText(playText, playX + 1, playY + 1, playFontSize, ColorAlpha(BLACK, 0.5f));
    DrawText(playText, playX, playY, playFontSize, isPlayHovered ? WHITE : Color{245, 240, 230, 255});

    // Settings Button
    DrawMenuOptionButton(settingsButton, "SETTINGS", 18, false, isSettingsHovered, lineDarkColor);
}
