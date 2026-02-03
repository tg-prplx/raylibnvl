#include "ui.h"
#include "addtnl.h"
#include "interfaceConfig.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    Rectangle panel;
    Rectangle dialog;
    float hintFont;
    float hintY;
} PanelLayout;

typedef struct {
    Rectangle box;
    float fontSize;
    float lineH;
    float pad;
} ChoiceLayout;

static bool choices_visible(GameState* g) {
    if (g->scene.choiceCount <= 0) return false;
    if (g->textAnimating) return false;
    if (g->dialogIndex < g->scene.dialogCount - 1) return false;
    return true;
}

static PanelLayout compute_panel_layout(GameState* g, int choicesCount) {
    PanelLayout layout;
    const float gapX = g->screen.sw / (float)widthGapPanelMultiplier;
    const float gapY = g->screen.sh / (float)heightGapPanelMultiplier;

    const float panelH = g->screen.sh / (float)heightPanelMultiplier - gapY;
    const float panelY = g->screen.sh - panelH - gapY;
    const float panelX = gapX;
    const float panelW = g->screen.sw - gapX * 2.0f;

    layout.panel = (Rectangle){ panelX, panelY, panelW, panelH };

    float choiceFontSize = g->screen.sh / 28.0f;
    float choiceLineH = choiceFontSize + 6.0f;
    float choicesH = choicesCount > 0 ? (choicesCount * choiceLineH + 10.0f) : 0.0f;
    layout.hintFont = g->screen.sh / 42.0f;
    float hintH = layout.hintFont + 6.0f;
    if (choicesH > panelH * 0.5f) choicesH = panelH * 0.5f;

    layout.dialog = (Rectangle){
        panelX + (float)textWidthGap,
        panelY + 6.0f,
        panelW - (float)textWidthGap * 2.0f,
        panelH - choicesH - hintH - 10.0f
    };
    layout.hintY = panelY + panelH - hintH;
    return layout;
}

static ChoiceLayout compute_choice_layout(GameState* g) {
    ChoiceLayout layout = {0};
    int count = g->scene.choiceCount;
    float fontSize = g->screen.sh / 28.0f;
    float pad = 18.0f;
    float maxAllowed = g->screen.sw * 0.6f;

    if (count <= 0) {
        layout.fontSize = fontSize;
        layout.lineH = fontSize + 6.0f;
        layout.pad = pad;
        return layout;
    }

    float maxWidth = 0.0f;
    while (fontSize > 12.0f) {
        maxWidth = 0.0f;
        for (int i = 0; i < count; i++) {
            float w = MeasureTextEx(g->panelFont, g->scene.choices[i].text, fontSize, 1.0f).x;
            if (w > maxWidth) maxWidth = w;
        }
        if (maxWidth <= maxAllowed) break;
        fontSize -= 1.0f;
    }

    float lineH = fontSize + 8.0f;
    float boxW = (maxWidth > maxAllowed ? maxAllowed : maxWidth) + pad * 2.0f;
    float boxH = count * lineH + pad * 2.0f;
    float boxX = (g->screen.sw - boxW) * 0.5f;
    float boxY = (g->screen.sh - boxH) * 0.5f;

    layout.box = (Rectangle){ boxX, boxY, boxW, boxH };
    layout.fontSize = fontSize;
    layout.lineH = lineH;
    layout.pad = pad;
    return layout;
}

static Rectangle choice_rect(GameState* g, Rectangle dialogBox, int index) {
    float choiceFontSize = g->screen.sh / 28.0f;
    float choiceLineH = choiceFontSize + 6.0f;
    float choiceY = dialogBox.y + dialogBox.height + 6.0f + index * choiceLineH;
    return (Rectangle){ dialogBox.x, choiceY, dialogBox.width, choiceFontSize + 4.0f };
}

static bool ui_button(Font font, const char* text, Vector2 pos, float fontSize, Color color) {
    Vector2 size = MeasureTextEx(font, text, fontSize, 1.0f);
    Rectangle hit = { pos.x, pos.y, size.x, size.y };
    Vector2 mouse = GetMousePosition();
    bool hover = CheckCollisionPointRec(mouse, hit);
    Color drawColor = hover ? (Color){255, 255, 0, 255} : color;
    DrawTextEx(font, text, pos, fontSize, 1.0f, drawColor);
    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

static char* copyTextByCodepoints(const char* src, int count) {
    const char* p = src;
    int bytes = 0;
    for (int i = 0; i < count && *p; i++) {
        int cpSize = 0;
        GetCodepointNext(p, &cpSize);
        bytes += cpSize;
        p += cpSize;
    }

    char* out = malloc((size_t)bytes + 1);
    memcpy(out, src, (size_t)bytes);
    out[bytes] = '\0';
    return out;
}

static void draw_text_panel(GameState* g, const char* text, const char* heroName, Color panelColor, bool showChoices) {
    const float spacing = 0.0f;
    PanelLayout layout = compute_panel_layout(g, showChoices ? g->scene.choiceCount : 0);
    const float panelX = layout.panel.x;
    const float panelY = layout.panel.y;
    const float panelW = layout.panel.width;
    const float panelH = layout.panel.height;

    DrawRectangle((int)panelX, (int)panelY, (int)panelW, (int)panelH, panelColor);

    const float heroPad = 5.0f;
    const float heroBoxPad = 10.0f;
    const float heroGapX = panelX + 15.0f;
    const float heroFontSize = 24.0f;
    const float heroSpacing = 1.0f;
    const Vector2 heroTextSize = MeasureTextEx(g->panelFont, heroName, heroFontSize, heroSpacing);

    const float heroBoxW = heroTextSize.x + heroBoxPad;
    const float heroBoxH = heroTextSize.y + heroBoxPad;
    const float heroBoxX = heroGapX;
    const float heroBoxY = panelY - heroBoxH;
    DrawRectangle((int)heroBoxX, (int)heroBoxY, (int)heroBoxW, (int)heroBoxH, panelColor);

    const float heroTextX = heroBoxX + heroPad;
    const float heroTextY = heroBoxY + heroPad;
    DrawTextEx(g->panelFont, heroName, (Vector2){ heroTextX, heroTextY }, heroFontSize, heroSpacing, RAYWHITE);

    int choicesCount = showChoices ? g->scene.choiceCount : 0;
    float choiceFontSize = g->screen.sh / 28.0f;
    float choiceLineH = choiceFontSize + 6.0f;
    Rectangle dialogBox = layout.dialog;

    const float maxFontSize = g->screen.sh / 16.0f;
    const float minFontSize = 6.0f;
    float fitted = FitFontSize(g->panelFont, text, dialogBox, maxFontSize, minFontSize, spacing);
    DrawTextWrapped(g->panelFont, text, dialogBox, fitted, spacing, RAYWHITE);

    if (choicesCount > 0) {
        float choiceY = dialogBox.y + dialogBox.height + 6.0f;
        for (int i = 0; i < choicesCount; i++) {
            Color clr = (i == g->selectedChoice) ? (Color){255, 255, 0, 255} : RAYWHITE;
            DrawTextEx(g->panelFont, g->scene.choices[i].text, (Vector2){ dialogBox.x, choiceY }, choiceFontSize, 1.0f, clr);
            choiceY += choiceLineH;
        }
    }

    const char* autoLabel = g->autoMode ? "Auto: On (A)" : "Auto: Off (A)";
    char hint[256];
    if (showChoices) {
        snprintf(hint, sizeof(hint), "Up/Down: Select   Enter: Choose   Esc: Menu");
    }
    else {
        snprintf(hint, sizeof(hint), "Space/Enter: Next   %s   Esc: Menu", autoLabel);
    }
    DrawTextEx(g->menuFont, hint, (Vector2){ dialogBox.x, layout.hintY }, layout.hintFont, 1.0f, (Color){200, 200, 200, 255});
}

static void draw_status(GameState* g) {
    if (g->statusTimer <= 0.0f) return;
    int fontSize = g->screen.sh / 32;
    DrawTextEx(g->menuFont, g->statusMessage, (Vector2){12, 12}, (float)fontSize, 1.0f, RAYWHITE);
}

static void draw_menu(GameState* g, const char** items, int count, int selected) {
    int fSize = g->screen.sh / 18;
    float spacing = 2.0f;
    float startY = g->screen.sh * 0.25f;
    for (int i = 0; i < count; i++) {
        Color color = (i == selected) ? (Color){255, 255, 0, 255} : RAYWHITE;
        Vector2 pos = { g->screen.sw * 0.12f, startY + i * (fSize + 10) };
        DrawTextEx(g->menuFont, items[i], pos, (float)fSize, spacing, color);
    }
}

static void draw_choice_modal(GameState* g) {
    ChoiceLayout layout = compute_choice_layout(g);
    DrawRectangle((int)layout.box.x, (int)layout.box.y, (int)layout.box.width, (int)layout.box.height, (Color){0, 0, 0, 200});
    DrawRectangleLines((int)layout.box.x, (int)layout.box.y, (int)layout.box.width, (int)layout.box.height, (Color){200, 200, 200, 255});

    float x = layout.box.x + layout.pad;
    float y = layout.box.y + layout.pad;
    for (int i = 0; i < g->scene.choiceCount; i++) {
        Color clr = (i == g->selectedChoice) ? (Color){255, 255, 0, 255} : RAYWHITE;
        DrawTextEx(g->panelFont, g->scene.choices[i].text, (Vector2){ x, y }, layout.fontSize, 1.0f, clr);
        y += layout.lineH;
    }
}

static const char* current_dialog_text(GameState* g) {
    if (!g->scene.dialog || g->scene.dialogCount == 0) return "";
    if (g->dialogIndex < 0) g->dialogIndex = 0;
    if (g->dialogIndex >= g->scene.dialogCount) g->dialogIndex = g->scene.dialogCount - 1;
    return g->scene.dialog[g->dialogIndex];
}

void ui_update(GameState* g, float dt) {
    if (IsKeyPressed(KEY_TAB)) g->showInterface = !g->showInterface;

    if (g->uiMode == UI_MODE_SCENE) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            g->uiMode = UI_MODE_MENU;
            return;
        }

        if (IsKeyPressed(KEY_A)) {
            g->autoMode = !g->autoMode;
            g->autoTimer = 0.0f;
        }

        const char* dialog = current_dialog_text(g);
        int total = GetCodepointCount(dialog);
        if (g->textAnimating) {
            g->shownFloat += dt * g->settings.textSpeed;
            int target = (int)g->shownFloat;
            if (target >= total) {
                target = total;
                g->textAnimating = false;
            }
            g->shownChars = target;
        }

        bool showChoices = choices_visible(g);
        if (showChoices) {
            if (IsKeyPressed(KEY_UP)) {
                g->selectedChoice--;
                if (g->selectedChoice < 0) g->selectedChoice = g->scene.choiceCount - 1;
            }
            if (IsKeyPressed(KEY_DOWN)) {
                g->selectedChoice++;
                if (g->selectedChoice >= g->scene.choiceCount) g->selectedChoice = 0;
            }
        }

        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
            if (g->textAnimating) {
                g->shownChars = total;
                g->shownFloat = (float)total;
                g->textAnimating = false;
            }
            else if (g->dialogIndex + 1 < g->scene.dialogCount) {
                g->dialogIndex++;
                g->shownChars = 0;
                g->shownFloat = 0.0f;
                g->textAnimating = true;
                g->autoTimer = 0.0f;
            }
            else if (showChoices) {
                game_scene_select_choice(g, g->selectedChoice);
            }
        }

        if (g->autoMode && !g->textAnimating && g->dialogIndex + 1 < g->scene.dialogCount) {
            g->autoTimer += dt;
            if (g->autoTimer > 1.2f) {
                g->dialogIndex++;
                g->shownChars = 0;
                g->shownFloat = 0.0f;
                g->textAnimating = true;
                g->autoTimer = 0.0f;
            }
        }
        if (g->autoMode && showChoices) {
            g->autoTimer = 0.0f;
        }

        if (showChoices && g->showInterface) {
            ChoiceLayout layout = compute_choice_layout(g);
            Vector2 mouse = GetMousePosition();
            for (int i = 0; i < g->scene.choiceCount; i++) {
                Rectangle hit = {
                    layout.box.x + layout.pad,
                    layout.box.y + layout.pad + i * layout.lineH,
                    layout.box.width - layout.pad * 2.0f,
                    layout.lineH
                };
                if (CheckCollisionPointRec(mouse, hit)) {
                    g->selectedChoice = i;
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        game_scene_select_choice(g, i);
                    }
                }
            }
        }

        if (IsKeyPressed(KEY_LEFT) && g->sceneId > 0) {
            game_request_scene(g, g->sceneId - 1);
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            game_request_scene(g, g->sceneId + 1);
        }

        if (g->showInterface) {
            PanelLayout layout = compute_panel_layout(g, g->scene.choiceCount);
            Vector2 autoPos = { layout.dialog.x, layout.hintY };
            Vector2 menuPos = { autoPos.x + MeasureTextEx(g->menuFont, "Auto", layout.hintFont, 1.0f).x + 24.0f, layout.hintY };
            if (ui_button(g->menuFont, "Auto", autoPos, layout.hintFont, RAYWHITE)) {
                g->autoMode = !g->autoMode;
                g->autoTimer = 0.0f;
            }
            if (ui_button(g->menuFont, "Menu", menuPos, layout.hintFont, RAYWHITE)) {
                g->uiMode = UI_MODE_MENU;
            }
        }
    }
    else if (g->uiMode == UI_MODE_MENU) {
        const int count = 5;
        if (IsKeyPressed(KEY_ESCAPE)) {
            g->uiMode = UI_MODE_SCENE;
            return;
        }
        if (IsKeyPressed(KEY_UP)) {
            g->menuIndex--;
            if (g->menuIndex < 0) g->menuIndex = count - 1;
        }
        if (IsKeyPressed(KEY_DOWN)) {
            g->menuIndex++;
            if (g->menuIndex >= count) g->menuIndex = 0;
        }
        if (g->menuIndex == 1 || g->menuIndex == 2) {
            if (IsKeyPressed(KEY_LEFT)) g->saveSlot--;
            if (IsKeyPressed(KEY_RIGHT)) g->saveSlot++;
            if (g->saveSlot < 0) g->saveSlot = 2;
            if (g->saveSlot > 2) g->saveSlot = 0;
        }
        if (IsKeyPressed(KEY_ENTER)) {
            ui_menu_action(g, g->menuIndex);
        }
    }
    else if (g->uiMode == UI_MODE_SETTINGS) {
        const int count = 4;
        if (IsKeyPressed(KEY_ESCAPE)) {
            g->uiMode = UI_MODE_MENU;
            return;
        }
        if (IsKeyPressed(KEY_UP)) {
            g->settingsIndex--;
            if (g->settingsIndex < 0) g->settingsIndex = count - 1;
        }
        if (IsKeyPressed(KEY_DOWN)) {
            g->settingsIndex++;
            if (g->settingsIndex >= count) g->settingsIndex = 0;
        }
        if (IsKeyPressed(KEY_LEFT)) ui_settings_action(g, g->settingsIndex, -1);
        if (IsKeyPressed(KEY_RIGHT)) ui_settings_action(g, g->settingsIndex, 1);
        if (IsKeyPressed(KEY_ENTER)) ui_settings_action(g, g->settingsIndex, 1);
    }
}

void ui_draw(GameState* g) {
    if (g->uiMode == UI_MODE_SCENE) {
        if (g->showInterface) {
            const char* hero = g->scene.heroName ? g->scene.heroName : "Unknown";
            const char* dialog = current_dialog_text(g);
            char* textToDraw = NULL;
            if (g->textAnimating) {
                textToDraw = copyTextByCodepoints(dialog, g->shownChars);
            }
            const char* shown = g->textAnimating ? textToDraw : dialog;
            bool showChoices = choices_visible(g);
            draw_text_panel(g, shown, hero, (Color){0, 0, 0, 150}, false);
            if (showChoices) draw_choice_modal(g);
            free(textToDraw);
        }
    }
    else if (g->uiMode == UI_MODE_MENU) {
        DrawRectangle(0, 0, g->screen.sw, g->screen.sh, (Color){0, 0, 0, 160});
        char saveLabel[64];
        char loadLabel[64];
        snprintf(saveLabel, sizeof(saveLabel), "Save (Slot %d)", g->saveSlot + 1);
        snprintf(loadLabel, sizeof(loadLabel), "Load (Slot %d)", g->saveSlot + 1);
        const char* items[] = {"Resume", saveLabel, loadLabel, "Settings", "Exit"};
        draw_menu(g, items, 5, g->menuIndex);
    }
    else if (g->uiMode == UI_MODE_SETTINGS) {
        DrawRectangle(0, 0, g->screen.sw, g->screen.sh, (Color){0, 0, 0, 160});
        char vol[64];
        char speed[64];
        snprintf(vol, sizeof(vol), "Music Volume: %d%%", (int)(g->settings.musicVolume * 100.0f));
        snprintf(speed, sizeof(speed), "Text Speed: %d", (int)g->settings.textSpeed);
        const char* items[] = {vol, speed, g->settings.fullscreen ? "Fullscreen: On" : "Fullscreen: Off", "Back"};
        draw_menu(g, items, 4, g->settingsIndex);
    }
    draw_status(g);
}
