#include "board.hpp"
#include "../lib/raylib.h"
#include "../UI Game/menu.hpp"
#include "../UI Game/settings.hpp"
#include "../Bot/bot.hpp"

int main(){
    int screenWidth = 696;
    int screenHeight = 696;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "Go Board Test");
    SetWindowMinSize(400, 400);
    SetTargetFPS(60);

    Board board;
    board.initAudio();
    board.setTurn(1);
    board.updateLayout(screenWidth, screenHeight);
    GameSettings settings;
    board.setSoundEnabled(settings.soundEnabled);
    board.setSoundVolume(settings.soundVolume);
    board.komi = settings.komi;
    bool menuOpen = true;
    bool settingsOpen = false;
    bool showScore = false;

    // 0: PvP, 1: Easy, 2: Medium, 3: Hard, 4: Adaptive
    int gameMode = 0;
    int lastBotMode = 2;
    const char* modeNames[] = {"PvP", "Bot: Easy", "Bot: Medium", "Bot: Hard", "Bot: Adaptive"};
    float botDelayTimer = 0.0f;

    while(!WindowShouldClose()){
        if (IsWindowResized()) {
            screenWidth = GetScreenWidth();
            screenHeight = GetScreenHeight();
            board.updateLayout(screenWidth, screenHeight);
        }

        Vector2 mouse = GetMousePosition();

        const char* settingsHudText = "[O] Settings";
        int settingsHudFontSize = 14;
        int settingsHudWidth = MeasureText(settingsHudText, settingsHudFontSize);
        Rectangle settingsHudRect = {
            static_cast<float>(screenWidth - settingsHudWidth - 22),
            33.0f,
            static_cast<float>(settingsHudWidth + 12),
            20.0f
        };

        if (settingsOpen) {
            if (IsKeyPressed(KEY_O)) {
                settingsOpen = false;
                SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                bool previewSound = false;
                SettingsAction action = HandleSettingsClick(mouse, screenWidth, screenHeight, !menuOpen, settings, previewSound);
                board.setSoundEnabled(settings.soundEnabled);
                board.setSoundVolume(settings.soundVolume);
                board.komi = settings.komi;
                if (previewSound) {
                    board.playStoneSound();
                }
                if (action == SettingsAction::Back) {
                    settingsOpen = false;
                    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
                } else if (action == SettingsAction::MainMenu) {
                    settingsOpen = false;
                    menuOpen = true;
                    board.reset();
                    board.setTurn(1);
                    showScore = false;
                    botDelayTimer = 0.0f;
                    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
                }
            }
        } else if (menuOpen) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                MenuAction action = HandleMenuClick(mouse, screenWidth, screenHeight, gameMode, lastBotMode);
                if (action == MenuAction::Play) {
                    menuOpen = false;
                    botDelayTimer = 0.0f;
                    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
                } else if (action == MenuAction::Settings) {
                    settingsOpen = true;
                    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
                }
            }
        } else {
            bool hudSettingsHovered = CheckCollisionPointRec(mouse, settingsHudRect);
            SetMouseCursor(hudSettingsHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

            if (IsKeyPressed(KEY_O) || (hudSettingsHovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
                settingsOpen = true;
                SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            } else {
                if (IsKeyPressed(KEY_M)) {
                    gameMode = (gameMode + 1) % 5;
                    botDelayTimer = 0.0f;
                }

                if (IsKeyPressed(KEY_S)) {
                    showScore = !showScore;
                }

                if (IsKeyPressed(KEY_R)) {
                    board.reset();
                    board.setTurn(1);
                    showScore = false;
                    botDelayTimer = 0.0f;
                }

                int humanTurn = settings.playerPlaysBlack ? 1 : 2;
                int botTurn = settings.playerPlaysBlack ? 2 : 1;
                Stone botStone = settings.playerPlaysBlack ? Stone::White : Stone::Black;

                if (IsKeyPressed(KEY_U)) {
                    if (gameMode == 0) {
                        board.undo();
                    } else {
                        if (board.currentTurn == humanTurn && board.history.size() >= 2) {
                            board.undo();
                            board.undo();
                        } else if (board.currentTurn == botTurn && board.canUndo()) {
                            board.undo();
                        }
                    }
                    botDelayTimer = 0.0f;
                }

                bool isBotTurn = (gameMode > 0) && (board.currentTurn == botTurn) && !board.isGameOver();

                if (!isBotTurn && !board.isGameOver()) {
                    if (IsKeyPressed(KEY_P)) {
                        board.pass();
                        botDelayTimer = 0.0f;
                    }
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        BoardPoint hoverPoint = board.ScreenToBoard(mouse);
                        if (board.applyMove(hoverPoint)) {
                            botDelayTimer = 0.0f;
                        }
                    }
                } else if (isBotTurn) {
                    botDelayTimer += GetFrameTime();
                    if (botDelayTimer >= 0.25f) {
                        BotLevel level = BotLevel::Adaptive;
                        if (gameMode == 1) level = BotLevel::Easy;
                        else if (gameMode == 2) level = BotLevel::Medium;
                        else if (gameMode == 3) level = BotLevel::Hard;

                        BoardPoint botMove = GoBot::chooseMove(board, botStone, level);
                        if (botMove.r == -1 && botMove.c == -1) {
                            board.pass();
                        } else {
                            board.applyMove(botMove);
                        }
                        botDelayTimer = 0.0f;
                    }
                }
            }
        }

        BeginDrawing();
            if (menuOpen) {
                if (settingsOpen) {
                    DrawSettings(mouse, screenWidth, screenHeight, false, settings);
                } else {
                    DrawMenu(mouse, screenWidth, screenHeight, gameMode);
                }
            } else {
                ClearBackground(RAYWHITE);

                // Ve ban co go va luoi
                board.DrawBase();

                if (showScore || board.isGameOver()) {
                    board.DrawTerritory();
                }

                // Ve quan co mo khi re chuot (Ghost stone)
                int botTurn = settings.playerPlaysBlack ? 2 : 1;
                if (!settingsOpen && !board.isGameOver() && !(gameMode > 0 && board.currentTurn == botTurn)) {
                    BoardPoint hoverPoint = board.ScreenToBoard(mouse);
                    Stone currentTurnStone = (board.currentTurn == 1) ? Stone::Black : Stone::White;
                    board.DrawGhost(hoverPoint, currentTurnStone);
                }

                // Ve cac quan co da dat
                board.DrawStones();
                
                // Ve giao dien thong tin
                if (board.isGameOver()) {
                    DrawText("GAME OVER (2 Passes)", 16, 14, 20, RED);
                } else {
                    const char* turnText = (board.currentTurn == static_cast<int>(Stone::Black)) ? "Turn: BLACK" : "Turn: WHITE";
                    if (board.consecutivePasses == 1) {
                        DrawText(TextFormat("%s (Prev Passed)", turnText), 16, 14, 19, MAROON);
                    } else {
                        DrawText(turnText, 16, 14, 20, BLACK);
                    }
                }

                DrawText(TextFormat("Mode [M]: %s | Captures B:%d W:%d", modeNames[gameMode], board.blackCaptures, board.whiteCaptures), 16, 36, 14, DARKGRAY);
                
                const char* guideText = "[P] Pass | [U] Undo | [S] Score | [R] Reset";
                int guideFontSize = 15;
                int guideWidth = MeasureText(guideText, guideFontSize);
                DrawText(guideText, screenWidth - guideWidth - 16, 16, guideFontSize, DARKGRAY);

                bool hudHovered = !settingsOpen && CheckCollisionPointRec(mouse, settingsHudRect);
                DrawRectangleRounded(settingsHudRect, 0.3f, 6, hudHovered ? ColorAlpha(DARKGRAY, 0.18f) : ColorAlpha(LIGHTGRAY, 0.35f));
                DrawRectangleRoundedLinesEx(settingsHudRect, 0.3f, 6, 1.0f, hudHovered ? BLACK : GRAY);
                DrawText(settingsHudText, static_cast<int>(settingsHudRect.x + 6.0f), 36, settingsHudFontSize, hudHovered ? BLACK : DARKGRAY);

                if (showScore || board.isGameOver()) {
                    BoardScore score = board.calculateScore();
                    int boxW = 390;
                    int boxH = 78;
                    int boxX = (screenWidth - boxW) / 2;
                    int boxY = screenHeight - boxH - 10;

                    DrawRectangle(boxX, boxY, boxW, boxH, ColorAlpha(WHITE, 0.94f));
                    DrawRectangleLines(boxX, boxY, boxW, boxH, DARKGRAY);

                    DrawText(TextFormat("Black: %.1f (Stones: %d, Territory: %d)", score.blackTotal, score.blackStones, score.blackTerritory), boxX + 12, boxY + 10, 15, BLACK);
                    DrawText(TextFormat("White: %.1f (Stones: %d, Territory: %d, Komi: %.1f)", score.whiteTotal, score.whiteStones, score.whiteTerritory, score.komi), boxX + 12, boxY + 30, 15, DARKGRAY);

                    const char* resultText = "Tied game!";
                    Color resultColor = DARKGRAY;
                    if (score.blackTotal > score.whiteTotal) {
                        resultText = TextFormat("Black %s by %.1f pts!", board.isGameOver() ? "WINS" : "leads", score.blackTotal - score.whiteTotal);
                        resultColor = BLACK;
                    } else if (score.whiteTotal > score.blackTotal) {
                        resultText = TextFormat("White %s by %.1f pts!", board.isGameOver() ? "WINS" : "leads", score.whiteTotal - score.blackTotal);
                        resultColor = DARKBLUE;
                    }
                    DrawText(resultText, boxX + 12, boxY + 51, 15, resultColor);
                }

                if (settingsOpen) {
                    DrawSettings(mouse, screenWidth, screenHeight, true, settings);
                }
            }
        EndDrawing();
    }

    board.closeAudio();
    CloseWindow();
    return 0;
}
