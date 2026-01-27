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
    int w;
    int h;
} RectSize;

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

static inline void drawTextPanel(const char* text, ScreenS* scr, Color clr, Font font) {
    RectSize gap = { scr->sw / widthGapPanelMultiplier, scr->sh / heightGapPanelMultiplier };
    Rectangle rctext = {gap.w + textWidthGap, scr->sh - (scr->sh / heightPanelMultiplier - gap.h) - gap.h, (scr->sw - gap.w * 2) - textWidthGap, 
        scr->sh / heightPanelMultiplier - gap.h};
    DrawRectangle(gap.w, scr->sh - (scr->sh / heightPanelMultiplier - gap.h) - gap.h, scr->sw - gap.w * 2, scr->sh / heightPanelMultiplier - gap.h, clr);
    float spacing = .0f;
    if (textAnim) {
        int total = GetCodepointCount(text);

        if (writedTextIndex < 0) writedTextIndex = 0;
        if (writedTextIndex > total) writedTextIndex = total;
        char* cutedText = copyTextByCodepoints(text, writedTextIndex);
        float size = FitFontSize(font, cutedText, rctext, scr->sh / 16, 6.0f, spacing);
        DrawTextWrapped(font, cutedText, rctext, size, spacing, RAYWHITE);
        free(cutedText);

        writedTextIndex++;

        if (writedTextIndex > total)
        {
            writedTextIndex = 0;
            textAnim = 0;
        }
    }
    else {
        float size = FitFontSize(font, text, rctext, scr->sh / 16, 6.0f, spacing);
        DrawTextWrapped(font, text, rctext, size, spacing, RAYWHITE);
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

void drawInterface(ScreenS* scr, Font panelFont, Font menuFont, Color* tint) {
        if (showInterface) {
            if (!IsKeyDown(KEY_SPACE)) {
                drawTextPanel("Соси мой хуй уебище ебаное я всю твою семью ебал, я мать твою ебал, бабушку твою ебал, деда твоего ебал мразота пидорасливая. СУКААААААААААААААААААААААААААААААААА А А А А. А А А А А. А А. А А. А. А А hjsfgh jdfhg fdjhg josfhd jgldfshjlg hafjlghdjflgh jdlfg jdfhgjl hdfjg dfhgjl dfhlgj dfhjghjdlf hgdjf hgjldfh gjld hlj ", scr, (Color){0, 0, 0, 125}, panelFont);
                drawTextMenu(scr, menuFont);
                *tint = WHITE;
            }
        }
        else {
            *tint = (Color){255, 255, 255, 125};
            drawMenuButton("Return Interface", scr, (Vector2){10, 10}, 64, menuFont, 2, changeInterface);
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
    Color tint = WHITE;
    ImageResize(&img, scr.sw, scr.sh);
    Texture2D imtx = LoadTextureFromImage(img);
    UnloadImage(img);

    while (!WindowShouldClose()) {
        scr = (ScreenS){ GetScreenWidth(), GetScreenHeight() };
        static int lastW = 1280;
        static int lastH = 720;

        if (scr.sw != lastW || scr.sh != lastH) {
            if (scr.sw != lastW) {
                scr.sh = (int)(scr.sw * 9.0f / 16.0f);
            }
            else {
                scr.sw = (int)(scr.sh * 16.0f / 9.0f);
            }
            SetWindowSize(scr.sw, scr.sh);
            lastW = scr.sw;
            lastH = scr.sh;
        }
        BeginDrawing();
        ClearBackground(BLACK);
        drawImageBackground(imtx, &scr, &tint);
        drawInterface(&scr, panelFont, menuFont, &tint);
        EndDrawing();
    }
    UnloadTexture(imtx);
    UnloadFont(panelFont);
    UnloadFont(menuFont);
    CloseWindow();
    return 0;
}