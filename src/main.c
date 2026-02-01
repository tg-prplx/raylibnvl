#include "addtnl.h"
#include "interfaceConfig.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef void (*Callback)(void);

bool showInterface = 1;
bool textAnim = 1;
int writedTextIndex = 0;

typedef struct {
    int sw;
    int sh;
} ScreenS;

typedef struct {
    const char* heroName;
    const char* panelText;
} Scene;

char* copyTextByCodepoints(const char* src, int count)
{
    const char* p = src;
    int bytes = 0;

    for (int i = 0; i < count && *p; i++)
    {
        int cpSize = 0;
        GetCodepointNext(p, &cpSize);
        bytes += cpSize;
        p += cpSize;
    }

    char* out = malloc(bytes + 1);
    memcpy(out, src, bytes);
    out[bytes] = '\0';
    return out;
}
static inline void drawTextPanel(Scene scn, ScreenS* scr, Color clr, Font font) {
    const float spacing = 0.0f;
    const float gapX = scr->sw / (float)widthGapPanelMultiplier;
    const float gapY = scr->sh / (float)heightGapPanelMultiplier;

    const float panelH = scr->sh / (float)heightPanelMultiplier - gapY;
    const float panelY = scr->sh - panelH - gapY;
    const float panelX = gapX;
    const float panelW = scr->sw - gapX * 2.0f;

    const float textX = panelX + (float)textWidthGap;
    const float textY = panelY;
    const float textW = panelW - (float)textWidthGap;
    const float textH = panelH;
    const Rectangle rcText = { textX, textY, textW, textH };
    DrawRectangle((int)panelX, (int)panelY, (int)panelW, (int)panelH, clr);

    const float heroPad = 5.0f;
    const float heroBoxPad = 10.0f;
    const float heroGapX = panelX + 15.0f;
    const float heroFontSize = 24.0f;
    const float heroSpacing = 1.0f;
    const Vector2 heroTextSize = MeasureTextEx(font, scn.heroName, heroFontSize, heroSpacing);

    const float heroBoxW = heroTextSize.x + heroBoxPad;
    const float heroBoxH = heroTextSize.y + heroBoxPad;
    const float heroBoxX = heroGapX;
    const float heroBoxY = panelY - heroBoxH;
    DrawRectangle((int)heroBoxX, (int)heroBoxY, (int)heroBoxW, (int)heroBoxH, clr);

    const float heroTextX = heroBoxX + heroPad;
    const float heroTextY = heroBoxY + heroPad;
    DrawTextEx(font, scn.heroName, (Vector2){ heroTextX, heroTextY }, heroFontSize, heroSpacing, RAYWHITE);

    const float maxFontSize = scr->sh / 16.0f;
    const float minFontSize = 6.0f;
    const char *fullText = scn.panelText;

    if (textAnim) {
        const int total = GetCodepointCount(fullText);

        if (writedTextIndex < 0) writedTextIndex = 0;
        if (writedTextIndex > total) writedTextIndex = total;

        char *cutText = copyTextByCodepoints(fullText, writedTextIndex);

        const float fitted = FitFontSize(font, cutText, rcText, maxFontSize, minFontSize, spacing);
        DrawTextWrapped(font, cutText, rcText, fitted, spacing, RAYWHITE);

        free(cutText);

        writedTextIndex++;

        if (writedTextIndex > total) {
            writedTextIndex = 0;
            textAnim = 0;
        }
    }
    else {
        const float fitted = FitFontSize(font, fullText, rcText, maxFontSize, minFontSize, spacing);
        DrawTextWrapped(font, fullText, rcText, fitted, spacing, RAYWHITE);
    }
}

static inline void DrawTextOutline(Font font, const char* text, Vector2 pos, float fontSize, float spacing, Color outline, Color fill, int outlineSize) {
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

static inline void drawImageBackground(Texture2D imtx, ScreenS* scr, Color* tint) {
        Rectangle src = {
            0, 0,
            (float)imtx.width,
            (float)imtx.height
        };

        Rectangle dst = {
            0, 0,
            (float)scr->sw,
            (float)scr->sh
        };
        DrawTexturePro(imtx, src, dst, (Vector2){0, 0}, .0f, *tint);
}

void drawInterface(ScreenS* scr, Font panelFont, Font menuFont, Color* tint, Scene scn) {
        if (showInterface) {
            if (!IsKeyDown(KEY_SPACE)) {
                drawTextPanel(scn, scr, (Color){0, 0, 0, 125}, panelFont);
                drawTextMenu(scr, menuFont);
                *tint = WHITE;
            }
        }
        else {
            *tint = (Color){255, 255, 255, 125};
            drawMenuButton("Return Interface", scr, (Vector2){10, 10}, 64, menuFont, 2, changeInterface);
        }
}

void resolutionControl(ScreenS* scr, int* lastW, int* lastH) {
    if (scr->sw != *lastW || scr->sh != *lastH) {
        if (scr->sw != *lastW) {
            scr->sh = (int)(scr->sw * 9.0f / 16.0f);
        }
        else {
            scr->sw = (int)(scr->sh * 16.0f / 9.0f);
        }
        SetWindowSize(scr->sw, scr->sh);
        *lastW = scr->sw;
        *lastH = scr->sh;
    }
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "raylibnvl");
    SetTargetFPS(60);

    ScreenS scr = { GetScreenWidth(), GetScreenHeight() };
    Font panelFont = LoadCyrillicFont(textPanelFont, fontLoadSize);
    Font menuFont = LoadCyrillicFont(textMenuFont, fontLoadSize);
    Image img = loadBackgroundByID(1);
    Scene scn = (Scene) {"мразота", "хуй"};
    Color tint = WHITE;
    Texture2D imtx = LoadTextureFromImage(img);
    UnloadImage(img);

    while (!WindowShouldClose()) {
        scr = (ScreenS){ GetScreenWidth(), GetScreenHeight() };
        static int lastW = 1280;
        static int lastH = 720;
        resolutionControl(&scr, &lastW, &lastH);
        BeginDrawing();
        ClearBackground(BLACK);
        drawImageBackground(imtx, &scr, &tint);
        drawInterface(&scr, panelFont, menuFont, &tint, scn);
        EndDrawing();
    }
    UnloadTexture(imtx);
    UnloadFont(panelFont);
    UnloadFont(menuFont);
    CloseWindow();
    return 0;
}