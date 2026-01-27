#include "addtnl.h"
#include "interfaceConfig.h"
#include <stdio.h>
#include <string.h>

typedef void (*Callback)(void);

bool showInterface = 1;

typedef struct {
    int sw;
    int sh;
} ScreenS;

typedef struct {
    int w;
    int h;
} RectSize;

static inline void drawTextPanel(const char* text, ScreenS* scr, Color clr, Font font) {
    RectSize gap = { scr->sw / widthGapPanelMultiplier, scr->sh / heightGapPanelMultiplier };
    Rectangle rctext = {gap.w + textWidthGap, scr->sh - (scr->sh / heightPanelMultiplier - gap.h) - gap.h, (scr->sw - gap.w * 2) - textWidthGap, scr->sh / heightPanelMultiplier - gap.h};
    DrawRectangle(gap.w, scr->sh - (scr->sh / heightPanelMultiplier - gap.h) - gap.h, scr->sw - gap.w * 2, scr->sh / heightPanelMultiplier - gap.h, clr);
    float spacing = 0.0f;
    float size = FitFontSize(font, text, rctext, 64.0f, 12.0f, spacing);
    DrawTextWrapped(font, text, rctext, size, spacing, RAYWHITE);
}

void DrawTextOutline(Font font, const char* text, Vector2 pos, float fontSize, float spacing, Color outline, Color fill, int outlineSize) {
    DrawTextEx(font, text, (Vector2){pos.x - outlineSize, pos.y}, fontSize, spacing, outline);
    DrawTextEx(font, text, (Vector2){pos.x + outlineSize, pos.y}, fontSize, spacing, outline);
    DrawTextEx(font, text, (Vector2){pos.x, pos.y - outlineSize}, fontSize, spacing, outline);
    DrawTextEx(font, text, (Vector2){pos.x, pos.y + outlineSize}, fontSize, spacing, outline);
    DrawTextEx(font, text, pos, fontSize, spacing, fill);
}

static void drawMenuButton(const char* text, ScreenS* scr, Vector2 textPos, int fSize, Font font, float spacing, Callback callbackFunction) {
    DrawTextOutline(font, text, textPos, fSize, spacing, BLACK, WHITE, textMenuOutlineSize);
    Vector2 mousePos = GetMousePosition();
    float w = MeasureTextEx(font, text, fSize, spacing).x;
    float h = fSize;
    Rectangle hit = { textPos.x, textPos.y, w, h };
    if (CheckCollisionPointRec(mousePos, hit) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        callbackFunction();
    }
}

static inline void changeInterface() {
    showInterface = !showInterface;
}

static void drawTextMenu(ScreenS* scr, Font font) {
    int fSize = scr->sh / heightGapPanelMultiplier - textMenuGapVertical;
    Vector2 textPos = (Vector2){scr->sw / widthGapPanelMultiplier + 5, scr->sh - fSize - textMenuGapVertical};
    drawMenuButton("Switch Interface", scr, textPos, fSize, font, 2, changeInterface);
}

Image loadBackgroundByID(int id) {
    char path[256];
    snprintf(path, sizeof(path), "assets/images/%d.png", id);
    return LoadImage(path);
}

int main(void)
{
    InitWindow(1600, 900, "raylibnvl");
    SetTargetFPS(30);

    ScreenS scr = { GetScreenWidth(), GetScreenHeight() };
    Font panelFont = LoadCyrillicFont(textPanelFont, 64);
    Font menuFont = LoadCyrillicFont(textMenuFont, 64);
    Image img = loadBackgroundByID(1);
    Color tint = WHITE;
    ImageResize(&img, scr.sw, scr.sh);
    Texture2D imtx = LoadTextureFromImage(img);
    UnloadImage(img);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(imtx, 0, 0, tint);
        if (showInterface) {
            if (!IsKeyDown(KEY_SPACE)) {
                drawTextPanel("Соси мой хуй уебище ебаное", &scr, (Color){0, 0, 0, 125}, panelFont);
                drawTextMenu(&scr, menuFont);
                tint = WHITE;
            }
        }
        else {
            tint = (Color){255, 255, 255, 125};
            drawMenuButton("Return Interface", &scr, (Vector2){10, 10}, 64, menuFont, 2, changeInterface);
        }
        EndDrawing();
    }
    UnloadTexture(imtx);
    UnloadFont(panelFont);
    UnloadFont(menuFont);
    CloseWindow();
    return 0;
}