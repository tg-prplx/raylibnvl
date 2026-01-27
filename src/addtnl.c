#include "addtnl.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

Font LoadCyrillicFont(const char *path, int fontSize) {
    int count = 0;

    int start = 0x0020;
    int end   = 0x04FF;
    int n = end - start + 1;

    int *codes = MemAlloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) codes[i] = start + i;

    Font f = LoadFontEx(path, fontSize, codes, n);

    MemFree(codes);
    return f;
}

float MeasureWrappedHeight(Font font, const char *text, float maxWidth, float fontSize, float spacing)
{
    const float lineH = fontSize + spacing;

    char line[2048];
    line[0] = '\0';

    float y = 0.0f;
    const char *p = text;

    while (*p)
    {
        while (*p == ' ') p++;

        if (*p == '\n')
        {
            line[0] = '\0';
            y += lineH;
            p++;
            continue;
        }

        char word[512];
        int wi = 0;
        while (*p && *p != ' ' && *p != '\n' && wi < (int)sizeof(word) - 1)
        {
            word[wi++] = *p++;
        }
        word[wi] = '\0';

        char test[2048];
        if (line[0] == '\0') snprintf(test, sizeof(test), "%s", word);
        else snprintf(test, sizeof(test), "%s %s", line, word);

        float w = MeasureTextEx(font, test, fontSize, spacing).x;

        if (w <= maxWidth)
        {
            strncpy(line, test, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        }
        else
        {
            if (line[0] != '\0')
            {
                y += lineH;
                line[0] = '\0';
            }

            float ww = MeasureTextEx(font, word, fontSize, spacing).x;

            if (ww <= maxWidth)
            {
                strncpy(line, word, sizeof(line) - 1);
                line[sizeof(line) - 1] = '\0';
            }
            else
            {
                int start = 0;
                int len = (int)strlen(word);

                while (start < len)
                {
                    int take = 1;

                    while (start + take <= len)
                    {
                        char part[512];
                        int n = take;
                        if (n >= (int)sizeof(part)) n = (int)sizeof(part) - 1;
                        memcpy(part, word + start, n);
                        part[n] = '\0';

                        float pw = MeasureTextEx(font, part, fontSize, spacing).x;
                        if (pw > maxWidth) break;

                        take++;
                    }

                    take--;
                    if (take < 1) take = 1;

                    y += lineH;
                    start += take;
                }
            }
        }
    }

    if (line[0] != '\0') y += lineH;

    return y;
}

void DrawTextWrapped(Font font, const char *text, Rectangle box, float fontSize, float spacing, Color tint)
{
    float x = box.x;
    float y = box.y;

    const float lineH = fontSize + spacing;

    char line[2048];
    line[0] = '\0';

    const char *p = text;

    while (*p)
    {
        while (*p == ' ') p++;

        if (*p == '\n')
        {
            if (line[0] != '\0')
            {
                DrawTextEx(font, line, (Vector2){x, y}, fontSize, spacing, tint);
                line[0] = '\0';
            }
            y += lineH;
            p++;
            continue;
        }

        char word[512];
        int wi = 0;

        while (*p && *p != ' ' && *p != '\n' && wi < (int)sizeof(word) - 1)
        {
            word[wi++] = *p++;
        }
        word[wi] = '\0';

        char test[2048];
        if (line[0] == '\0') snprintf(test, sizeof(test), "%s", word);
        else snprintf(test, sizeof(test), "%s %s", line, word);

        float w = MeasureTextEx(font, test, fontSize, spacing).x;

        if (w <= box.width)
        {
            strncpy(line, test, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        }
        else
        {
            if (line[0] != '\0')
            {
                DrawTextEx(font, line, (Vector2){x, y}, fontSize, spacing, tint);
                y += lineH;
                line[0] = '\0';
            }

            float ww = MeasureTextEx(font, word, fontSize, spacing).x;

            if (ww <= box.width)
            {
                strncpy(line, word, sizeof(line) - 1);
                line[sizeof(line) - 1] = '\0';
            }
            else
            {
                int start = 0;
                int len = (int)strlen(word);

                while (start < len)
                {
                    int take = 1;

                    while (start + take <= len)
                    {
                        char part[512];
                        int n = take;
                        if (n >= (int)sizeof(part)) n = (int)sizeof(part) - 1;
                        memcpy(part, word + start, n);
                        part[n] = '\0';

                        float pw = MeasureTextEx(font, part, fontSize, spacing).x;
                        if (pw > box.width) break;

                        take++;
                    }

                    take--;
                    if (take < 1) take = 1;

                    char part[512];
                    int n = take;
                    if (n >= (int)sizeof(part)) n = (int)sizeof(part) - 1;
                    memcpy(part, word + start, n);
                    part[n] = '\0';

                    DrawTextEx(font, part, (Vector2){x, y}, fontSize, spacing, tint);
                    y += lineH;

                    start += take;
                }
            }
        }
    }

    if (line[0] != '\0')
    {
        DrawTextEx(font, line, (Vector2){x, y}, fontSize, spacing, tint);
    }
}

float FitFontSize(Font font, const char *text, Rectangle box, float maxSize, float minSize, float spacing)
{
    for (float s = maxSize; s >= minSize; s -= 1.0f)
    {
        float h = MeasureWrappedHeight(font, text, box.width, s, spacing);
        if (h <= box.height) return s;
    }
    return minSize;
}