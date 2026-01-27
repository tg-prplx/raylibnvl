#pragma once
#include "raylib.h"
float MeasureWrappedHeight(Font font, const char *text, float maxWidth, float fontSize, float spacing);
void DrawTextWrapped(Font font, const char *text, Rectangle box, float fontSize, float spacing, Color tint);
float FitFontSize(Font font, const char *text, Rectangle box, float maxSize, float minSize, float spacing);
Font LoadCyrillicFont(const char *path, int fontSize);