#include "raylib.h"
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdio.h>

// Screen Navigation States
typedef enum {
    STATE_MENU,
    STATE_HELP,
    STATE_NAME_INPUT,
    STATE_GAME
} ScreenState;

// Game Identifiers
typedef enum {
    GAME_NONE,
    GAME_TIC_TAC_TOE,
    GAME_REACTION_MAZE,
    GAME_CARD_MATCH,
    GAME_PIANO_TILES,
    GAME_TIME_ECHO
} GameID;

// Architecture Core State Machine Variables
ScreenState currentScreenState = STATE_MENU;
GameID currentSelectedGame = GAME_NONE;
int gameSubMode = 0; 
int activeTurnSystem = 0; 
char player1Name[32] = "Player 1";
char player2Name[32] = "Player 2";
int activeInputField = 0; 
int p1NameLen = 8;
int p2NameLen = 8;

// --- Backend Logic Variables ---
char tttBoard[9];
int mazeSeq[200];
int mazeLen = 0;
int userStep = 0;
bool showSeqActive = false;
int currentMazeGridSize = 4;
float mazeTimer = 0.0f;
int mazeFlashIndex = 0;
bool flashOn = false;

char cardVals[36] = {'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R',
                     'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R'};
int cardOpen[36];
int firstCard = -1, secondCard = -1;
int p1Score = 0, p2Score = 0;
float cardSleepTimer = 0.0f;
bool cardWaiting = false;

char pianoTargetChar = 'A';
int activePianoColumn = 0;
float pianoCountdown = 3.0f;

int echoPhase = 0; 
int playerXPos = 0;
int obstaclePos[4] = {3, 5, 2, 4};
int EchoCollectedCount = 0;
float echoStepTimer = 0.0f;

bool showMessageOverlay = false;
char overlayTitle[64] = "";
char overlayMessage[256] = "";
bool showConfirmationBox = false;
bool exitPortalTriggered = false;

// Premium Clean Palette
Color bgColor     = (Color){ 10, 12, 16, 255 };      
Color panelColor  = (Color){ 24, 26, 36, 255 };      
Color accentColor = (Color){ 0, 210, 255, 255 };     
Color textColor   = (Color){ 230, 230, 235, 255 };   
Color hoverColor  = (Color){ 0, 160, 200, 255 };     
Color gridBgColor = (Color){ 36, 40, 56, 255 };      

// Global Font Object for Clean Text
Font cleanFont = { 0 };

// Forward Declarations
void StartMazeGame(void);
void StartCardGame(void);
void GeneratePianoTile(void);
void StartPianoGame(void);
void StartTimeEchoGame(void);
void StartTicTacToe(void);

void TriggerMessage(const char* title, const char* message) {
    strcpy(overlayTitle, title);
    strcpy(overlayMessage, message);
    showMessageOverlay = true;
}

int EvaluateTTTBoard() {
    int p[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    for (int i = 0; i < 8; i++) {
        if (tttBoard[p[i][0]] == 'O' && tttBoard[p[i][1]] == 'O' && tttBoard[p[i][2]] == 'O') return +10;
        if (tttBoard[p[i][0]] == 'X' && tttBoard[p[i][1]] == 'X' && tttBoard[p[i][2]] == 'X') return -10;
    }
    return 0;
}

int MinimaxAlgorithm(int depth, int isMax) {
    int score = EvaluateTTTBoard();
    if (score == 10) return score - depth;
    if (score == -10) return score + depth;
    int open = 0; for(int i=0; i<9; i++) if(tttBoard[i]==' ') open=1;
    if (!open) return 0;
    if (isMax) {
        int best = -1000;
        for (int i = 0; i < 9; i++) {
            if (tttBoard[i] == ' ') {
                tttBoard[i] = 'O';
                int val = MinimaxAlgorithm(depth + 1, 0);
                if (val > best) best = val;
                tttBoard[i] = ' ';
            }
        }
        return best;
    } else {
        int best = 1000;
        for (int i = 0; i < 9; i++) {
            if (tttBoard[i] == ' ') {
                tttBoard[i] = 'X';
                int val = MinimaxAlgorithm(depth + 1, 1);
                if (val < best) best = val;
                tttBoard[i] = ' ';
            }
        }
        return best;
    }
}

void ExecuteOptimalAIMove() {
    int bestVal = -1000; int targetIdx = -1;
    for (int i = 0; i < 9; i++) {
        if (tttBoard[i] == ' ') {
            tttBoard[i] = 'O';
            int moveVal = MinimaxAlgorithm(0, 0);
            tttBoard[i] = ' ';
            if (moveVal > bestVal) { bestVal = moveVal; targetIdx = i; }
        }
    }
    if (targetIdx != -1) tttBoard[targetIdx] = 'O';
}

void CheckTTTResult() {
    int score = EvaluateTTTBoard();
    if (score == -10) {
        char msg[64]; sprintf(msg, "%s Victory State Secured!", (gameSubMode == 1) ? player1Name : "User Alpha:");
        TriggerMessage("Match Termination", msg); currentScreenState = STATE_MENU; return;
    } else if (score == 10) {
        char msg[64]; sprintf(msg, "%s System Dominance Confirmed!", (gameSubMode == 1) ? player2Name : "Minimax Engine:");
        TriggerMessage("Match Termination", msg); currentScreenState = STATE_MENU; return;
    }
    int draw = 1; for (int i = 0; i < 9; i++) if (tttBoard[i] == ' ') draw = 0;
    if (draw) { TriggerMessage("Match Termination", "Execution Tied!"); currentScreenState = STATE_MENU; }
}

void StartTicTacToe() {
    currentScreenState = STATE_GAME;
    for (int i = 0; i < 9; i++) tttBoard[i] = ' ';
    if (gameSubMode == 0 && activeTurnSystem == 1) { ExecuteOptimalAIMove(); activeTurnSystem = 0; }
}

void StartMazeGame() {
    currentScreenState = STATE_GAME;
    if (mazeLen <= 20) currentMazeGridSize = 4;
    else if (mazeLen <= 30) currentMazeGridSize = 5;
    else currentMazeGridSize = 6;
    
    userStep = 0; 
    showSeqActive = true;
    mazeFlashIndex = 0;
    mazeTimer = 0.0f;
    flashOn = true;
    
    int totalCells = currentMazeGridSize * currentMazeGridSize;
    mazeSeq[mazeLen] = rand() % totalCells; 
    mazeLen++;
}

void StartCardGame() {
    currentScreenState = STATE_GAME;
    firstCard = -1; secondCard = -1; p1Score = 0; p2Score = 0; cardWaiting = false;
    for (int i = 35; i > 0; i--) { 
        int j = rand() % (i + 1); 
        char t = cardVals[i]; cardVals[i] = cardVals[j]; cardVals[j] = t; 
    }
    for (int i = 0; i < 36; i++) cardOpen[i] = 0;
}

void GeneratePianoTile() {
    activePianoColumn = rand() % 4;
    pianoTargetChar = 'A' + (rand() % 26);
    pianoCountdown = 3.0f;
}

void StartPianoGame() {
    currentScreenState = STATE_GAME;
    GeneratePianoTile();
}

void StartTimeEchoGame() {
    currentScreenState = STATE_GAME;
    echoPhase = 0; playerXPos = 0; EchoCollectedCount = 0; echoStepTimer = 0.0f;
    obstaclePos[0] = 3; obstaclePos[1] = 5; obstaclePos[2] = 2; obstaclePos[3] = 4;
}

void ProcessEchoStep() {
    for (int i = 0; i < 4; i++) {
        if (echoPhase == 0) obstaclePos[i] = (obstaclePos[i] + 1) % 8;
        else obstaclePos[i] = (obstaclePos[i] - 1 + 8) % 8;
    }
    for (int r = 0; r < 4; r++) {
        if (obstaclePos[r] == playerXPos) {
            TriggerMessage("Vector Failure", "Obstruction Detected: Session Termination.");
            currentScreenState = STATE_MENU;
        }
    }
}

void RouteGameLaunch() {
    if (currentSelectedGame == GAME_TIC_TAC_TOE || currentSelectedGame == GAME_CARD_MATCH) { 
        currentScreenState = STATE_NAME_INPUT;
        activeInputField = 0;
    }
    else if (currentSelectedGame == GAME_REACTION_MAZE) { mazeLen = 0; StartMazeGame(); }
    else if (currentSelectedGame == GAME_PIANO_TILES) { StartPianoGame(); }
    else if (currentSelectedGame == GAME_TIME_ECHO) { StartTimeEchoGame(); }
}

bool DrawCustomButton(Rectangle rect, const char* text, Color baseColor, Color hColor, Color txtColor, float fontSize) {
    Vector2 mousePos = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mousePos, rect);
    DrawRectangleRounded(rect, 0.15f, 4, hovered ? hColor : baseColor);
    DrawRectangleRoundedLines(rect, 0.15f, 4, 1, Fade(txtColor, 0.3f));

    Vector2 textSize = MeasureTextEx(cleanFont, text, fontSize, 1.0f);
    DrawTextEx(cleanFont, text, (Vector2){ rect.x + (rect.width - textSize.x)/2, rect.y + (rect.height - textSize.y)/2 }, fontSize, 1.0f, txtColor);
    
    return (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

int main(void) {
    const int screenWidth = 850;
    const int screenHeight = 700;
    
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "Modern 5-in-1 Portal Architecture");
    SetTargetFPS(60);
    srand((unsigned int)time(NULL));

    // SYSTEM FONT LOADING: Avoids gandi pixelated default writing
    cleanFont = LoadFontEx("C:\\Windows\\Fonts\\arial.ttf", 48, 0, 0);
    if (cleanFont.texture.id == 0) {
        cleanFont = GetFontDefault(); // Fallback just in case
    }

    Rectangle menuButtons[6];
    for(int i = 0; i < 6; i++) {
        menuButtons[i] = (Rectangle){ 150, (float)(150 + i * 72), 550, 52 };
    }

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();
        
        if (!showMessageOverlay && currentScreenState == STATE_GAME) {
            if (currentSelectedGame == GAME_REACTION_MAZE && showSeqActive) {
                mazeTimer += deltaTime;
                float currentDelay = (mazeLen > 80) ? 0.25f : 0.60f;
                if (mazeTimer >= currentDelay) {
                    mazeTimer = 0.0f;
                    if (flashOn) flashOn = false;
                    else {
                        mazeFlashIndex++;
                        flashOn = true;
                        if (mazeFlashIndex >= mazeLen) showSeqActive = false;
                    }
                }
            }
            else if (currentSelectedGame == GAME_CARD_MATCH && cardWaiting) {
                cardSleepTimer += deltaTime;
                if (cardSleepTimer >= 0.70f) {
                    cardSleepTimer = 0.0f;
                    cardWaiting = false;
                    if (cardVals[firstCard] == cardVals[secondCard]) {
                        cardOpen[firstCard] = cardOpen[secondCard] = 1;
                        if (activeTurnSystem == 0) p1Score++; else p2Score++;
                    } else {
                        if (gameSubMode == 1) activeTurnSystem = 1 - activeTurnSystem;
                    }
                    firstCard = -1; secondCard = -1;
                    int complete = 1; for(int k=0; k<36; k++) if(!cardOpen[k]) complete=0;
                    if (complete) {
                        char wins[128];
                        if (gameSubMode == 0) sprintf(wins, "Solo Run Matrix Extraction COMPLETE.");
                        else if (p1Score > p2Score) sprintf(wins, "%s Victory!", player1Name);
                        else if (p2Score > p1Score) sprintf(wins, "%s Victory!", player2Name);
                        else sprintf(wins, "Match Tied: %d pairs each.", p1Score);
                        TriggerMessage("Complete Matrix", wins);
                        currentScreenState = STATE_MENU;
                    }
                }
            }
            else if (currentSelectedGame == GAME_PIANO_TILES) {
                pianoCountdown -= deltaTime;
                if (pianoCountdown <= 0.0f) {
                    TriggerMessage("Cycle Breach", "Input failure: Timeout constraint.");
                    currentScreenState = STATE_MENU;
                }
                int key = GetKeyPressed();
                if (key >= 'A' && key <= 'Z') {
                    if (key == pianoTargetChar) GeneratePianoTile();
                    else {
                        TriggerMessage("Cycle Breach", "Target identifier mismatch.");
                        currentScreenState = STATE_MENU;
                    }
                }
            }
            else if (currentSelectedGame == GAME_TIME_ECHO) {
                echoStepTimer += deltaTime;
                if (echoStepTimer >= 0.60f) {
                    echoStepTimer = 0.0f;
                    ProcessEchoStep();
                }
                if (IsKeyPressed(KEY_RIGHT)) {
                    if (echoPhase == 0) {
                        playerXPos++;
                        if (playerXPos == 6) { EchoCollectedCount = 1; echoPhase = 1; }
                    } else {
                        playerXPos--;
                        if (playerXPos == 0 && EchoCollectedCount == 1) {
                            TriggerMessage("Portal Victory", "Time re-rewind safe port integration COMPLETE.");
                            currentScreenState = STATE_MENU;
                        }
                    }
                    for (int r = 0; r < 4; r++) {
                        if (obstaclePos[r] == playerXPos) {
                            TriggerMessage("Vector Failure", "Collision verified.");
                            currentScreenState = STATE_MENU;
                        }
                    }
                }
            }
        }

        if (currentScreenState == STATE_NAME_INPUT && !showMessageOverlay) {
            int charKey = GetCharPressed();
            if (activeInputField == 0) {
                if ((charKey >= 32) && (charKey <= 125) && (p1NameLen < 31)) { player1Name[p1NameLen] = (char)charKey; p1NameLen++; player1Name[p1NameLen] = '\0'; }
                if (IsKeyPressed(KEY_BACKSPACE) && p1NameLen > 0) { p1NameLen--; player1Name[p1NameLen] = '\0'; }
            } else {
                if ((charKey >= 32) && (charKey <= 125) && (p2NameLen < 31)) { player2Name[p2NameLen] = (char)charKey; p2NameLen++; player2Name[p2NameLen] = '\0'; }
                if (IsKeyPressed(KEY_BACKSPACE) && p2NameLen > 0) { p2NameLen--; player2Name[p2NameLen] = '\0'; }
            }
        }

        BeginDrawing();
        ClearBackground(bgColor);

        if (currentScreenState == STATE_MENU) {
            Vector2 tw = MeasureTextEx(cleanFont, "5 IN 1 MODERN PORTAL ENGINE", 36.0f, 1.0f);
            DrawTextEx(cleanFont, "5 IN 1 MODERN PORTAL ENGINE", (Vector2){ (screenWidth - tw.x)/2, 40 }, 36.0f, 1.0f, accentColor);
            DrawRectangle((screenWidth - 550)/2, 95, 550, 2, accentColor);
        } else if (currentScreenState == STATE_HELP) {
            Vector2 tw = MeasureTextEx(cleanFont, "OPERATIONAL MANUAL", 32.0f, 1.0f);
            DrawTextEx(cleanFont, "OPERATIONAL MANUAL", (Vector2){ (screenWidth - tw.x)/2, 40 }, 32.0f, 1.0f, accentColor);
        } else if (currentScreenState == STATE_NAME_INPUT) {
            Vector2 tw = MeasureTextEx(cleanFont, "PROFILE REGISTRATION SYSTEM", 32.0f, 1.0f);
            DrawTextEx(cleanFont, "PROFILE REGISTRATION SYSTEM", (Vector2){ (screenWidth - tw.x)/2, 40 }, 32.0f, 1.0f, accentColor);
        }

        if (currentScreenState == STATE_MENU) {
            if (DrawCustomButton(menuButtons[0], "Structural System 1: Classic Tic-Tac-Toe", panelColor, hoverColor, textColor, 20.0f)) { currentSelectedGame = GAME_TIC_TAC_TOE; currentScreenState = STATE_HELP; }
            if (DrawCustomButton(menuButtons[1], "Structural System 2: Adaptive Reaction Maze", panelColor, hoverColor, textColor, 20.0f)) { currentSelectedGame = GAME_REACTION_MAZE; currentScreenState = STATE_HELP; }
            if (DrawCustomButton(menuButtons[2], "Structural System 3: Memory Matrix Cards", panelColor, hoverColor, textColor, 20.0f)) { currentSelectedGame = GAME_CARD_MATCH; currentScreenState = STATE_HELP; }
            if (DrawCustomButton(menuButtons[3], "Structural System 4: Piano Rhythm Tiles", panelColor, hoverColor, textColor, 20.0f)) { currentSelectedGame = GAME_PIANO_TILES; currentScreenState = STATE_HELP; }
            if (DrawCustomButton(menuButtons[4], "Structural System 5: Time-Echo phase Runner", panelColor, hoverColor, textColor, 20.0f)) { currentSelectedGame = GAME_TIME_ECHO; currentScreenState = STATE_HELP; }
            if (DrawCustomButton(menuButtons[5], "SHUTDOWN PORTAL ARCHITECTURE", MAROON, RED, WHITE, 20.0f)) { exitPortalTriggered = true; }
        }

        else if (currentScreenState == STATE_HELP) {
            DrawRectangleRounded((Rectangle){100, 120, 650, 280}, 0.05f, 4, panelColor);
            
            if (currentSelectedGame == GAME_TIC_TAC_TOE) {
                DrawTextEx(cleanFont, "Game: Tic-Tac-Toe", (Vector2){120, 140}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, "- Flawless Minimax engine validation run.\n- Players execute target alignment on a 3x3 matrix.\n- Requires strategic sequence lane acquisition.\n- Complete 3 units in straight matrix lanes to acquire win.", (Vector2){120, 180}, 16.0f, 1.0f, textColor);
                DrawTextEx(cleanFont, "SELECT GAME ENVIRONMENT MODE:", (Vector2){120, 300}, 15.0f, 1.0f, accentColor);
                if (DrawCustomButton((Rectangle){120, 330, 280, 45}, "vs Computer (AI)", gameSubMode == 0 ? accentColor : gridBgColor, hoverColor, textColor, 16.0f)) gameSubMode = 0;
                if (DrawCustomButton((Rectangle){420, 330, 280, 45}, "Local Two-Player PvP", gameSubMode == 1 ? accentColor : gridBgColor, hoverColor, textColor, 16.0f)) gameSubMode = 1;
            }
            else if (currentSelectedGame == GAME_REACTION_MAZE) {
                DrawTextEx(cleanFont, "Game: Reaction Maze", (Vector2){120, 140}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, "- Continuous flash sequencing analysis.\n- Replicate matrix flashes inside specified order constraints.\n- Level-up complexity auto-scales from 4x4 up to 6x6 grid.\n- Execution failure triggers instant process reset.", (Vector2){120, 180}, 16.0f, 1.0f, textColor);
            }
            else if (currentSelectedGame == GAME_CARD_MATCH) {
                DrawTextEx(cleanFont, "Game: Memory Matrix", (Vector2){120, 140}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, "- Deployed on a professional 6x6 matrix layout.\n- Unlock and analyze card pair positioning matrix.\n- Failed identification triggers reverse block flipping.\n- Secure victory by maximizing analytical extraction pairs count.", (Vector2){120, 180}, 16.0f, 1.0f, textColor);
                DrawTextEx(cleanFont, "SELECT GAME ENVIRONMENT MODE:", (Vector2){120, 300}, 15.0f, 1.0f, accentColor);
                if (DrawCustomButton((Rectangle){120, 330, 280, 45}, "Solo Matrix Run", gameSubMode == 0 ? accentColor : gridBgColor, hoverColor, textColor, 16.0f)) gameSubMode = 0;
                if (DrawCustomButton((Rectangle){420, 330, 280, 45}, "Dual Match Faceoff", gameSubMode == 1 ? accentColor : gridBgColor, hoverColor, textColor, 16.0f)) gameSubMode = 1;
            }
            else if (currentSelectedGame == GAME_PIANO_TILES) {
                DrawTextEx(cleanFont, "Game: Piano Rhythm", (Vector2){120, 140}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, "- Continuous alphanumeric item target tracking.\n- Input precise equivalent keyboard identifiers inside 3-sec limit.\n- Functional speed cycle accelerates dynamically.", (Vector2){120, 180}, 16.0f, 1.0f, textColor);
            }
            else if (currentSelectedGame == GAME_TIME_ECHO) {
                DrawTextEx(cleanFont, "Game: Time-Echo phase Runner", (Vector2){120, 140}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, "- Dual phase navigation matrix simulation.\n- Forward Phase: Navigate vector coordinate field to claim NODE.\n- Reverse Phase: RETRACE exact path. Time rewind active.\n- Complete navigation without collisions.", (Vector2){120, 180}, 16.0f, 1.0f, textColor);
            }

            if (DrawCustomButton((Rectangle){150, 500, 550, 55}, "LAUNCH GAME INFRASTRUCTURE UNIT", SKYBLUE, DARKBLUE, WHITE, 22.0f)) {
                if (currentSelectedGame == GAME_TIC_TAC_TOE || currentSelectedGame == GAME_CARD_MATCH) currentScreenState = STATE_NAME_INPUT;
                else RouteGameLaunch();
            }
            if (DrawCustomButton((Rectangle){20, 620, 180, 40}, "< Dashboard", gridBgColor, hoverColor, textColor, 16.0f)) currentScreenState = STATE_MENU;
        }

        else if (currentScreenState == STATE_NAME_INPUT) {
            DrawRectangleRounded((Rectangle){150, 150, 550, 80}, 0.05f, 4, activeInputField == 0 ? hoverColor : panelColor);
            DrawTextEx(cleanFont, "PLAYER 1 ALPHA IDENTIFIER:", (Vector2){170, 165}, 14.0f, 1.0f, accentColor);
            DrawTextEx(cleanFont, player1Name, (Vector2){170, 190}, 24.0f, 1.0f, textColor);

            if (gameSubMode == 1) {
                DrawRectangleRounded((Rectangle){150, 260, 550, 80}, 0.05f, 4, activeInputField == 1 ? hoverColor : panelColor);
                DrawTextEx(cleanFont, "PLAYER 2 BETA IDENTIFIER:", (Vector2){170, 275}, 14.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, player2Name, (Vector2){170, 300}, 24.0f, 1.0f, textColor);
            }

            DrawTextEx(cleanFont, "Click on input boxes to focus. Use BACKSPACE to edit profiles.", (Vector2){150, 370}, 14.0f, 1.0f, GRAY);

            Vector2 mPos = GetMousePosition();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(mPos, (Rectangle){150, 150, 550, 80})) activeInputField = 0;
                if (gameSubMode == 1 && CheckCollisionPointRec(mPos, (Rectangle){150, 260, 550, 80})) activeInputField = 1;
            }

            if (DrawCustomButton((Rectangle){150, 450, 550, 55}, "CONFIRM REGISTRATION & START EXECUTION", GREEN, LIME, bgColor, 20.0f)) {
                if (gameSubMode == 1) {
                    showMessageOverlay = true; 
                    strcpy(overlayTitle, "WHO GOES FIRST?");
                    strcpy(overlayMessage, "Configure Initial Action Sequence Priorities Below.\nShould Player 1 Alpha receive priority turn initially?");
                } else {
                    activeTurnSystem = 0;
                    if (currentSelectedGame == GAME_TIC_TAC_TOE) StartTicTacToe();
                    else StartCardGame();
                }
            }
            if (DrawCustomButton((Rectangle){20, 620, 180, 40}, "< Manual", gridBgColor, hoverColor, textColor, 16.0f)) currentScreenState = STATE_HELP;
        }

        else if (currentScreenState == STATE_GAME) {
            if (DrawCustomButton((Rectangle){20, 620, 180, 40}, "< Forfeit Match", MAROON, RED, WHITE, 16.0f)) showConfirmationBox = true;

            if (currentSelectedGame == GAME_TIC_TAC_TOE) {
                char turnMsg[64];
                sprintf(turnMsg, "Current Active Match Turn: %s", (activeTurnSystem == 0) ? player1Name : player2Name);
                DrawTextEx(cleanFont, turnMsg, (Vector2){245, 120}, 18.0f, 1.0f, accentColor);

                int size = 110, startX = 245, startY = 170, padding = 8;
                for (int i = 0; i < 9; i++) {
                    int r = i / 3; int c = i % 3;
                    Rectangle cellRec = { (float)(startX + c*(size+padding)), (float)(startY + r*(size+padding)), (float)size, (float)size };
                    
                    if (tttBoard[i] == ' ') {
                        if (DrawCustomButton(cellRec, "", panelColor, hoverColor, textColor, 32.0f) && !cardWaiting) {
                            tttBoard[i] = (activeTurnSystem == 0) ? 'X' : 'O';
                            CheckTTTResult();
                            if (currentScreenState == STATE_GAME) { 
                                if (gameSubMode == 0) {
                                    ExecuteOptimalAIMove();
                                    CheckTTTResult();
                                } else {
                                    activeTurnSystem = 1 - activeTurnSystem;
                                }
                            }
                        }
                    } else {
                        DrawRectangleRounded(cellRec, 0.1f, 4, gridBgColor);
                        char s[2] = { tttBoard[i], '\0' };
                        Vector2 tw = MeasureTextEx(cleanFont, s, 40.0f, 1.0f);
                        DrawTextEx(cleanFont, s, (Vector2){ cellRec.x + (size - tw.x)/2, cellRec.y + (size - 40.0f)/2 }, 40.0f, 1.0f, tttBoard[i] == 'X' ? ORANGE : SKYBLUE);
                    }
                }
            }

            else if (currentSelectedGame == GAME_REACTION_MAZE) {
                char lvBuf[64]; sprintf(lvBuf, "Maze Level: %d | Step: %d/%d", mazeLen, userStep, mazeLen);
                DrawTextEx(cleanFont, lvBuf, (Vector2){200, 110}, 18.0f, 1.0f, accentColor);

                int maxSpace = 380;
                int size = maxSpace / currentMazeGridSize;
                int startX = 425 - (maxSpace / 2);
                int startY = 160;
                int totalCells = currentMazeGridSize * currentMazeGridSize;

                for (int i = 0; i < totalCells; i++) {
                    int r = i / currentMazeGridSize; int c = i % currentMazeGridSize;
                    Rectangle cellRec = { (float)(startX + c*size), (float)(startY + r*size), (float)(size - 4), (float)(size - 4) };

                    if (showSeqActive && flashOn && (mazeSeq[mazeFlashIndex] == i)) {
                        DrawRectangleRounded(cellRec, 0.05f, 4, GOLD);
                    } else {
                        if (DrawCustomButton(cellRec, "", panelColor, showSeqActive ? panelColor : hoverColor, textColor, 20.0f) && !showSeqActive) {
                            if (i == mazeSeq[userStep]) {
                                userStep++;
                                if (userStep == mazeLen) StartMazeGame();
                            } else {
                                TriggerMessage("Sequence Failure", "Incorrect order selection.");
                                currentScreenState = STATE_MENU;
                            }
                        }
                    }
                }
            }

            else if (currentSelectedGame == GAME_CARD_MATCH) {
                char scBuf[128];
                if(gameSubMode == 1)
                    sprintf(scBuf, "%s: %d | %s: %d - Turn: %s", player1Name, p1Score, player2Name, p2Score, (activeTurnSystem == 0) ? player1Name : player2Name);
                else
                    sprintf(scBuf, "Solo Run | Pairs Found: %d", p1Score);
                DrawTextEx(cleanFont, scBuf, (Vector2){150, 110}, 16.0f, 1.0f, accentColor);

                int size = 62, startX = 220, startY = 150, padding = 6;
                for (int i = 0; i < 36; i++) {
                    int r = i / 6; int c = i % 6;
                    Rectangle cellRec = { (float)(startX + c*(size+padding)), (float)(startY + r*(size+padding)), (float)size, (float)size };

                    if (cardOpen[i]) {
                        DrawRectangleRounded(cellRec, 0.1f, 4, gridBgColor);
                        char s[2] = { cardVals[i], '\0' };
                        Vector2 tw = MeasureTextEx(cleanFont, s, 24.0f, 1.0f);
                        DrawTextEx(cleanFont, s, (Vector2){ cellRec.x + (size - tw.x)/2, cellRec.y + (size - 24.0f)/2 }, 24.0f, 1.0f, GRAY);
                    } else if (i == firstCard || i == secondCard) {
                        DrawRectangleRounded(cellRec, 0.1f, 4, accentColor);
                        char s[2] = { cardVals[i], '\0' };
                        Vector2 tw = MeasureTextEx(cleanFont, s, 24.0f, 1.0f);
                        DrawTextEx(cleanFont, s, (Vector2){ cellRec.x + (size - tw.x)/2, cellRec.y + (size - 24.0f)/2 }, 24.0f, 1.0f, bgColor);
                    } else {
                        if (DrawCustomButton(cellRec, "?", panelColor, hoverColor, textColor, 22.0f) && !cardWaiting) {
                            if (firstCard == -1) firstCard = i;
                            else if (secondCard == -1 && i != firstCard) {
                                secondCard = i;
                                cardWaiting = true;
                                cardSleepTimer = 0.0f;
                            }
                        }
                    }
                }
            }

            else if (currentSelectedGame == GAME_PIANO_TILES) {
                DrawRectangle(160, 120, 516, 15, gridBgColor);
                float progressWidth = (pianoCountdown / 3.0f) * 516;
                DrawRectangle(160, 120, (int)progressWidth, 15, pianoCountdown < 1.0f ? RED : GREEN);

                int width = 120, height = 340, startX = 160, startY = 150, padding = 12;
                for (int i = 0; i < 4; i++) {
                    Rectangle cellRec = { (float)(startX + i*(width+padding)), (float)startY, (float)width, (float)height };
                    DrawRectangleRounded(cellRec, 0.05f, 4, panelColor);
                    DrawRectangleLinesEx(cellRec, 2, gridBgColor);

                    if (i == activePianoColumn) {
                        DrawRectangleRounded((Rectangle){cellRec.x+4, cellRec.y+4, cellRec.width-8, cellRec.height-8}, 0.05f, 4, accentColor);
                        char s[2] = { pianoTargetChar, '\0' };
                        Vector2 tw = MeasureTextEx(cleanFont, s, 40.0f, 1.0f);
                        DrawTextEx(cleanFont, s, (Vector2){ cellRec.x + (width - tw.x)/2, cellRec.y + (height - 40.0f)/2 }, 40.0f, 1.0f, bgColor);
                    }
                }
            }

            else if (currentSelectedGame == GAME_TIME_ECHO) {
                char phBuf[128];
                sprintf(phBuf, "Phase: %s | Nodes: %d/1", (echoPhase == 0) ? "FORWARD" : "REWIND", EchoCollectedCount);
                DrawTextEx(cleanFont, phBuf, (Vector2){150, 110}, 16.0f, 1.0f, echoPhase == 0 ? SKYBLUE : ORANGE);

                int size = 68, startX = 150, startY = 160;
                for (int r = 0; r < 4; r++) {
                    for (int c = 0; c < 8; c++) {
                        Rectangle cellRec = { (float)(startX + c*size), (float)(startY + r*size), (float)(size-4), (float)(size-4) };
                        DrawRectangleRounded(cellRec, 0.05f, 4, panelColor);

                        if (c == playerXPos) {
                            DrawRectangleRounded(cellRec, 0.05f, 4, GREEN);
                            Vector2 tw = MeasureTextEx(cleanFont, "PLYR", 14.0f, 1.0f);
                            DrawTextEx(cleanFont, "PLYR", (Vector2){ cellRec.x + (size - 4 - tw.x)/2, cellRec.y + (size - 4 - 14.0f)/2 }, 14.0f, 1.0f, bgColor);
                        } else if (obstaclePos[r] == c) {
                            DrawRectangleRounded(cellRec, 0.05f, 4, RED);
                            Vector2 tw = MeasureTextEx(cleanFont, "CRSH", 14.0f, 1.0f);
                            DrawTextEx(cleanFont, "CRSH", (Vector2){ cellRec.x + (size - 4 - tw.x)/2, cellRec.y + (size - 4 - 14.0f)/2 }, 14.0f, 1.0f, textColor);
                        } else if (r == 2 && c == 6 && EchoCollectedCount == 0) {
                            DrawRectangleRounded(cellRec, 0.05f, 4, GOLD);
                            Vector2 tw = MeasureTextEx(cleanFont, "NODE", 14.0f, 1.0f);
                            DrawTextEx(cleanFont, "NODE", (Vector2){ cellRec.x + (size - 4 - tw.x)/2, cellRec.y + (size - 4 - 14.0f)/2 }, 14.0f, 1.0f, bgColor);
                        }
                    }
                }
                DrawTextEx(cleanFont, "Use [RIGHT ARROW] Key on Keyboard to move.", (Vector2){150, 460}, 14.0f, 1.0f, GRAY);
            }
        }

        if (showConfirmationBox) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(bgColor, 0.85f));
            Rectangle boxRec = { 200, 250, 450, 200 };
            DrawRectangleRounded(boxRec, 0.05f, 4, panelColor);
            DrawRectangleLinesEx(boxRec, 2, accentColor);
            DrawTextEx(cleanFont, "ABANDON SESSION?", (Vector2){220, 275}, 20.0f, 1.0f, MAROON);
            DrawTextEx(cleanFont, "Are you sure you want to forfeit this session?", (Vector2){220, 315}, 14.0f, 1.0f, textColor);
            if (DrawCustomButton((Rectangle){230, 380, 180, 45}, "Yes, Forfeit", MAROON, RED, WHITE, 16.0f)) { showConfirmationBox = false; currentScreenState = STATE_MENU; }
            if (DrawCustomButton((Rectangle){440, 380, 180, 45}, "No, Keep Playing", gridBgColor, hoverColor, textColor, 16.0f)) showConfirmationBox = false;
        }

        if (showMessageOverlay) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(bgColor, 0.85f));
            Rectangle boxRec = { 200, 250, 450, 180 };
            DrawRectangleRounded(boxRec, 0.05f, 4, panelColor);
            
            if (currentScreenState == STATE_NAME_INPUT) {
                DrawRectangleLinesEx(boxRec, 2, accentColor);
                DrawTextEx(cleanFont, overlayTitle, (Vector2){220, 270}, 22.0f, 1.0f, accentColor);
                DrawTextEx(cleanFont, overlayMessage, (Vector2){220, 315}, 14.0f, 1.0f, textColor);
                if (DrawCustomButton((Rectangle){230, 375, 180, 40}, "Yes (P1 Alpha)", GREEN, LIME, bgColor, 16.0f)) { activeTurnSystem = 0; showMessageOverlay = false; if (currentSelectedGame == GAME_TIC_TAC_TOE) StartTicTacToe(); else StartCardGame(); }
                if (DrawCustomButton((Rectangle){440, 375, 180, 40}, "No (P2 Beta)", ORANGE, RED, textColor, 16.0f)) { activeTurnSystem = 1; showMessageOverlay = false; if (currentSelectedGame == GAME_TIC_TAC_TOE) StartTicTacToe(); else StartCardGame(); }
            } else {
                DrawRectangleLinesEx(boxRec, 2, GOLD);
                DrawTextEx(cleanFont, overlayTitle, (Vector2){220, 270}, 22.0f, 1.0f, GOLD);
                DrawTextEx(cleanFont, overlayMessage, (Vector2){220, 315}, 14.0f, 1.0f, textColor);
                if (DrawCustomButton((Rectangle){325, 375, 200, 40}, "ACKNOWLEDGE", GOLD, ORANGE, bgColor, 16.0f)) showMessageOverlay = false;
            }
        }

        EndDrawing();
        if (exitPortalTriggered) break;
    }

    // Unload font from memory on exit
    UnloadFont(cleanFont);
    CloseWindow();
    return 0;
}