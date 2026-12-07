#pragma once

#include <algorithm>
#include <cmath>
#include "../lib/raylib.h"
#include "menu.hpp"

struct GameSettings {
    bool soundEnabled = true;
    float soundVolume = 0.90f;
    float komi = 5.5f;
    bool playerPlaysBlack = true;
};

enum class SettingsAction {
    None = 0,
    Back = 1,
    MainMenu = 2
};

inline Rectangle GetSettingsPanel(int screenWidth = 696, int screenHeight = 696) {
    float panelW = std::min(440.0f, static_cast<float>(screenWidth) - 40.0f);
    float panelH = std::min(360.0f, static_cast<float>(screenHeight) - 40.0f);
    float panelX = (static_cast<float>(screenWidth) - panelW) * 0.5f;
    float panelY = (static_cast<float>(screenHeight) - panelH) * 0.5f;
    return {panelX, panelY, panelW, panelH};
}

inline void GetSettingsControlBounds(Rectangle panel, float& ctrlX, float& ctrlW) {
    float labelCol = (panel.width < 390.0f) ? 104.0f : 126.0f;
    ctrlX = panel.x + labelCol;
    ctrlW = panel.width - labelCol - 24.0f;
}

inline Rectangle GetSettingsSoundButton(int index, int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float ctrlX = 0.0f;
    float ctrlW = 0.0f;
    GetSettingsControlBounds(panel, ctrlX, ctrlW);
    float gap = 10.0f;
    float btnW = (ctrlW - gap) * 0.5f;
    return {ctrlX + static_cast<float>(index) * (btnW + gap), panel.y + 82.0f, btnW, 34.0f};
}

inline Rectangle GetSettingsVolumeMinusButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float ctrlX = 0.0f;
    float ctrlW = 0.0f;
    GetSettingsControlBounds(panel, ctrlX, ctrlW);
    return {ctrlX, panel.y + 130.0f, 32.0f, 34.0f};
}

inline Rectangle GetSettingsVolumeBar(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float ctrlX = 0.0f;
    float ctrlW = 0.0f;
    GetSettingsControlBounds(panel, ctrlX, ctrlW);
    float barX = ctrlX + 38.0f;
    float barW = std::max(40.0f, ctrlW - 124.0f);
    return {barX, panel.y + 137.0f, barW, 20.0f};
}

inline Rectangle GetSettingsVolumePlusButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle bar = GetSettingsVolumeBar(screenWidth, screenHeight);
    return {bar.x + bar.width + 6.0f, bar.y - 7.0f, 32.0f, 34.0f};
}

inline Rectangle GetSettingsKomiButton(int index, int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float ctrlX = 0.0f;
    float ctrlW = 0.0f;
    GetSettingsControlBounds(panel, ctrlX, ctrlW);
    float gap = 6.0f;
    float btnW = (ctrlW - 3.0f * gap) * 0.25f;
    return {ctrlX + static_cast<float>(index) * (btnW + gap), panel.y + 178.0f, btnW, 34.0f};
}

inline Rectangle GetSettingsColorButton(int index, int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float ctrlX = 0.0f;
    float ctrlW = 0.0f;
    GetSettingsControlBounds(panel, ctrlX, ctrlW);
    float gap = 10.0f;
    float btnW = (ctrlW - gap) * 0.5f;
    return {ctrlX + static_cast<float>(index) * (btnW + gap), panel.y + 226.0f, btnW, 34.0f};
}

inline Rectangle GetSettingsBackButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float btnW = 180.0f;
    float btnH = 46.0f;
    float btnX = panel.x + (panel.width - btnW) * 0.5f;
    float btnY = panel.y + 286.0f;
    return {btnX, btnY, btnW, btnH};
}

inline Rectangle GetSettingsResumeButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle panel = GetSettingsPanel(screenWidth, screenHeight);
    float btnW = 148.0f;
    float btnH = 46.0f;
    float gap = 16.0f;
    float startX = panel.x + (panel.width - (2.0f * btnW + gap)) * 0.5f;
    return {startX, panel.y + 286.0f, btnW, btnH};
}

inline Rectangle GetSettingsMainMenuButton(int screenWidth = 696, int screenHeight = 696) {
    Rectangle resume = GetSettingsResumeButton(screenWidth, screenHeight);
    return {resume.x + resume.width + 16.0f, resume.y, resume.width, resume.height};
}

inline SettingsAction HandleSettingsClick(Vector2 mouse, int screenWidth, int screenHeight, bool inGame,
                                          GameSettings& settings, bool& soundPreviewRequested) {
    soundPreviewRequested = false;

    if (CheckCollisionPointRec(mouse, GetSettingsSoundButton(0, screenWidth, screenHeight))) {
        bool wasOff = !settings.soundEnabled;
        settings.soundEnabled = true;
        soundPreviewRequested = wasOff;
        return SettingsAction::None;
    }
    if (CheckCollisionPointRec(mouse, GetSettingsSoundButton(1, screenWidth, screenHeight))) {
        settings.soundEnabled = false;
        return SettingsAction::None;
    }

    if (CheckCollisionPointRec(mouse, GetSettingsVolumeMinusButton(screenWidth, screenHeight))) {
        float nextVol = std::round((settings.soundVolume - 0.10f) * 10.0f) / 10.0f;
        settings.soundVolume = std::clamp(nextVol, 0.0f, 1.0f);
        soundPreviewRequested = settings.soundEnabled && settings.soundVolume > 0.0f;
        return SettingsAction::None;
    }
    if (CheckCollisionPointRec(mouse, GetSettingsVolumePlusButton(screenWidth, screenHeight))) {
        float nextVol = std::round((settings.soundVolume + 0.10f) * 10.0f) / 10.0f;
        settings.soundVolume = std::clamp(nextVol, 0.0f, 1.0f);
        settings.soundEnabled = true;
        soundPreviewRequested = true;
        return SettingsAction::None;
    }

    Rectangle volBar = GetSettingsVolumeBar(screenWidth, screenHeight);
    Rectangle volHit = {volBar.x, volBar.y - 7.0f, volBar.width, volBar.height + 14.0f};
    if (CheckCollisionPointRec(mouse, volHit)) {
        float ratio = (mouse.x - volBar.x) / volBar.width;
        float snapped = std::round(std::clamp(ratio, 0.0f, 1.0f) * 10.0f) / 10.0f;
        settings.soundVolume = snapped;
        if (snapped > 0.0f) {
            settings.soundEnabled = true;
            soundPreviewRequested = true;
        }
        return SettingsAction::None;
    }

    const float komiValues[] = {0.5f, 5.5f, 6.5f, 7.5f};
    for (int i = 0; i < 4; ++i) {
        if (CheckCollisionPointRec(mouse, GetSettingsKomiButton(i, screenWidth, screenHeight))) {
            settings.komi = komiValues[i];
            return SettingsAction::None;
        }
    }

    if (CheckCollisionPointRec(mouse, GetSettingsColorButton(0, screenWidth, screenHeight))) {
        settings.playerPlaysBlack = true;
        return SettingsAction::None;
    }
    if (CheckCollisionPointRec(mouse, GetSettingsColorButton(1, screenWidth, screenHeight))) {
        settings.playerPlaysBlack = false;
        return SettingsAction::None;
    }

    if (inGame) {
        if (CheckCollisionPointRec(mouse, GetSettingsResumeButton(screenWidth, screenHeight))) {
            return SettingsAction::Back;
        }
        if (CheckCollisionPointRec(mouse, GetSettingsMainMenuButton(screenWidth, screenHeight))) {
            return SettingsAction::MainMenu;
        }
    } else {
        if (CheckCollisionPointRec(mouse, GetSettingsBackButton(screenWidth, screenHeight))) {
            return SettingsAction::Back;
        }
    }

    return SettingsAction::None;
}

inline void DrawSettings(Vector2 mousePosition, int screenWidth, int screenHeight, bool inGame,
                         const GameSettings& settings) {
    const Rectangle boardRect = GetSettingsPanel(screenWidth, screenHeight);
    const Rectangle soundOnBtn = GetSettingsSoundButton(0, screenWidth, screenHeight);
    const Rectangle soundOffBtn = GetSettingsSoundButton(1, screenWidth, screenHeight);
    const Rectangle volMinusBtn = GetSettingsVolumeMinusButton(screenWidth, screenHeight);
    const Rectangle volBar = GetSettingsVolumeBar(screenWidth, screenHeight);
    const Rectangle volPlusBtn = GetSettingsVolumePlusButton(screenWidth, screenHeight);
    const Rectangle blackBtn = GetSettingsColorButton(0, screenWidth, screenHeight);
    const Rectangle whiteBtn = GetSettingsColorButton(1, screenWidth, screenHeight);

    Rectangle komiBtns[4];
    bool komiHovered[4] = {false, false, false, false};
    bool anyHovered = false;

    const bool soundOnHovered = CheckCollisionPointRec(mousePosition, soundOnBtn);
    const bool soundOffHovered = CheckCollisionPointRec(mousePosition, soundOffBtn);
    const bool volMinusHovered = CheckCollisionPointRec(mousePosition, volMinusBtn);
    const Rectangle volHit = {volBar.x, volBar.y - 7.0f, volBar.width, volBar.height + 14.0f};
    const bool volBarHovered = CheckCollisionPointRec(mousePosition, volHit);
    const bool volPlusHovered = CheckCollisionPointRec(mousePosition, volPlusBtn);
    const bool blackHovered = CheckCollisionPointRec(mousePosition, blackBtn);
    const bool whiteHovered = CheckCollisionPointRec(mousePosition, whiteBtn);

    anyHovered = soundOnHovered || soundOffHovered || volMinusHovered || volBarHovered ||
                 volPlusHovered || blackHovered || whiteHovered;

    for (int i = 0; i < 4; ++i) {
        komiBtns[i] = GetSettingsKomiButton(i, screenWidth, screenHeight);
        komiHovered[i] = CheckCollisionPointRec(mousePosition, komiBtns[i]);
        anyHovered = anyHovered || komiHovered[i];
    }

    Rectangle backBtn = GetSettingsBackButton(screenWidth, screenHeight);
    Rectangle resumeBtn = GetSettingsResumeButton(screenWidth, screenHeight);
    Rectangle mainMenuBtn = GetSettingsMainMenuButton(screenWidth, screenHeight);
    bool backHovered = !inGame && CheckCollisionPointRec(mousePosition, backBtn);
    bool resumeHovered = inGame && CheckCollisionPointRec(mousePosition, resumeBtn);
    bool mainMenuHovered = inGame && CheckCollisionPointRec(mousePosition, mainMenuBtn);
    anyHovered = anyHovered || backHovered || resumeHovered || mainMenuHovered;

    SetMouseCursor(anyHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    // Background: dimmed overlay over active board or solid menu charcoal
    if (inGame) {
        DrawRectangle(0, 0, screenWidth, screenHeight, ColorAlpha({20, 16, 13, 255}, 0.72f));
    } else {
        ClearBackground({32, 28, 25, 255});
    }

    const Color woodColor = {220, 179, 92, 255};
    const Color lineDarkColor = {50, 35, 20, 255};
    const Color blackStoneColor = {25, 25, 25, 255};
    const Color whiteStoneColor = {245, 245, 245, 255};

    float panelW = boardRect.width;
    float panelH = boardRect.height;
    float panelX = boardRect.x;
    float panelY = boardRect.y;

    // Board drop shadow & wooden panel base
    DrawRectangleRec({panelX + 6.0f, panelY + 6.0f, panelW, panelH}, ColorAlpha(BLACK, 0.35f));
    DrawRectangleRec(boardRect, woodColor);
    DrawRectangleLinesEx(boardRect, 3.0f, lineDarkColor);

    // Decorative inner grid lines
    float gridMarginX = 35.0f;
    float gridMarginY = 30.0f;
    float gridW = panelW - 2.0f * gridMarginX;
    float gridH = panelH - 2.0f * gridMarginY;
    int gridCols = 6;
    int gridRows = 5;
    float stepX = gridW / (gridCols - 1);
    float stepY = gridH / (gridRows - 1);
    Color faintLineColor = ColorAlpha(lineDarkColor, 0.18f);

    for (int r = 0; r < gridRows; ++r) {
        float y = panelY + gridMarginY + r * stepY;
        DrawLineEx({panelX + gridMarginX, y}, {panelX + panelW - gridMarginX, y}, 1.0f, faintLineColor);
    }
    for (int c = 0; c < gridCols; ++c) {
        float x = panelX + gridMarginX + c * stepX;
        DrawLineEx({x, panelY + gridMarginY}, {x, panelY + panelH - gridMarginY}, 1.0f, faintLineColor);
    }

    // Header: SETTINGS
    const char* title = "SETTINGS";
    int titleFontSize = 34;
    int titleWidth = MeasureText(title, titleFontSize);
    int titleX = static_cast<int>(panelX + (panelW - titleWidth) * 0.5f);
    int titleY = static_cast<int>(panelY + 20.0f);
    DrawText(title, titleX + 2, titleY + 2, titleFontSize, ColorAlpha(woodColor, 0.4f));
    DrawText(title, titleX, titleY, titleFontSize, lineDarkColor);
    DrawLineEx({panelX + 24.0f, panelY + 66.0f}, {panelX + panelW - 24.0f, panelY + 66.0f},
               1.5f, ColorAlpha(lineDarkColor, 0.35f));

    // Row labels
    int labelX = static_cast<int>(panelX + 24.0f);
    int labelFontSize = (panelW < 390.0f) ? 16 : 18;
    DrawText("Sound", labelX, static_cast<int>(panelY + 90.0f), labelFontSize, lineDarkColor);
    DrawText("Volume", labelX, static_cast<int>(panelY + 138.0f), labelFontSize, lineDarkColor);
    DrawText("Komi", labelX, static_cast<int>(panelY + 186.0f), labelFontSize, lineDarkColor);
    DrawText("Play As", labelX, static_cast<int>(panelY + 234.0f), labelFontSize, lineDarkColor);

    // Row 1: Sound ON / OFF
    DrawMenuOptionButton(soundOnBtn, "ON", 16, settings.soundEnabled, soundOnHovered, lineDarkColor);
    DrawMenuOptionButton(soundOffBtn, "OFF", 16, !settings.soundEnabled, soundOffHovered, lineDarkColor);

    // Row 2: Volume [-][===bar===][+] 90%
    DrawMenuOptionButton(volMinusBtn, "-", 18, false, volMinusHovered, lineDarkColor);
    DrawMenuOptionButton(volPlusBtn, "+", 18, false, volPlusHovered, lineDarkColor);

    DrawRectangleRounded(volBar, 0.45f, 8, ColorAlpha(lineDarkColor, 0.16f));
    float displayVol = settings.soundEnabled ? settings.soundVolume : 0.0f;
    if (displayVol > 0.0f) {
        Rectangle fillBar = {volBar.x, volBar.y, volBar.width * displayVol, volBar.height};
        Color barFill = volBarHovered ? Color{65, 45, 30, 255} : Color{45, 32, 22, 255};
        DrawRectangleRounded(fillBar, 0.45f, 8, barFill);
    }
    DrawRectangleRoundedLinesEx(volBar, 0.45f, 8, 1.5f, volBarHovered ? lineDarkColor : ColorAlpha(lineDarkColor, 0.65f));

    int volPct = static_cast<int>(std::round(settings.soundVolume * 100.0f));
    const char* pctText = TextFormat("%d%%", volPct);
    int pctFontSize = 15;
    int pctX = static_cast<int>(volPlusBtn.x + volPlusBtn.width + 6.0f);
    int pctY = static_cast<int>(volPlusBtn.y + (volPlusBtn.height - pctFontSize) * 0.5f);
    DrawText(pctText, pctX, pctY, pctFontSize, settings.soundEnabled ? lineDarkColor : ColorAlpha(lineDarkColor, 0.45f));

    // Row 3: Komi 0.5 / 5.5 / 6.5 / 7.5
    const float komiValues[] = {0.5f, 5.5f, 6.5f, 7.5f};
    const char* komiLabels[] = {"0.5", "5.5", "6.5", "7.5"};
    for (int i = 0; i < 4; ++i) {
        bool selected = std::fabs(settings.komi - komiValues[i]) < 0.01f;
        DrawMenuOptionButton(komiBtns[i], komiLabels[i], 15, selected, komiHovered[i], lineDarkColor);
    }

    // Row 4: Play As (Black / White) with mini stone indicator
    DrawMenuOptionButton(blackBtn, "  Black", 16, settings.playerPlaysBlack, blackHovered, lineDarkColor);
    DrawMenuOptionButton(whiteBtn, "  White", 16, !settings.playerPlaysBlack, whiteHovered, lineDarkColor);

    float dotR = 6.5f;
    Vector2 blackDot = {blackBtn.x + 18.0f, blackBtn.y + blackBtn.height * 0.5f};
    DrawCircleV(blackDot, dotR, blackStoneColor);
    DrawCircleLines(static_cast<int>(blackDot.x), static_cast<int>(blackDot.y), dotR, {90, 90, 90, 255});

    Vector2 whiteDot = {whiteBtn.x + 18.0f, whiteBtn.y + whiteBtn.height * 0.5f};
    DrawCircleV(whiteDot, dotR, whiteStoneColor);
    DrawCircleLines(static_cast<int>(whiteDot.x), static_cast<int>(whiteDot.y), dotR, {160, 160, 160, 255});

    // Bottom buttons
    if (inGame) {
        DrawMenuOptionButton(resumeBtn, "RESUME", 19, true, resumeHovered, lineDarkColor);
        DrawMenuOptionButton(mainMenuBtn, "MAIN MENU", 18, false, mainMenuHovered, lineDarkColor);
    } else {
        DrawMenuOptionButton(backBtn, "BACK", 22, true, backHovered, lineDarkColor);
    }
}
