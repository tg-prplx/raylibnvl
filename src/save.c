#include "save.h"
#include "jsmn.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int jsoneq(const char* json, jsmntok_t* tok, const char* s) {
    int len = tok->end - tok->start;
    return (tok->type == JSMN_STRING && (int)strlen(s) == len &&
            strncmp(json + tok->start, s, (size_t)len) == 0);
}

static int skip_token(jsmntok_t* tokens, int index) {
    int count = 1;
    jsmntok_t* tok = &tokens[index];
    if (tok->type == JSMN_ARRAY) {
        int idx = index + 1;
        for (int i = 0; i < tok->size; i++) {
            int skipped = skip_token(tokens, idx);
            idx += skipped;
            count += skipped;
        }
    }
    else if (tok->type == JSMN_OBJECT) {
        int idx = index + 1;
        int pairs = tok->size / 2;
        for (int i = 0; i < pairs; i++) {
            int keySkip = skip_token(tokens, idx);
            idx += keySkip;
            count += keySkip;
            int valSkip = skip_token(tokens, idx);
            idx += valSkip;
            count += valSkip;
        }
    }
    return count;
}

static int token_int(const char* json, jsmntok_t* tok, int fallback) {
    if (tok->type != JSMN_PRIMITIVE && tok->type != JSMN_STRING) return fallback;
    char buf[64];
    int len = tok->end - tok->start;
    if (len <= 0 || len >= (int)sizeof(buf)) return fallback;
    memcpy(buf, json + tok->start, (size_t)len);
    buf[len] = '\0';
    return atoi(buf);
}

static double token_double(const char* json, jsmntok_t* tok, double fallback) {
    if (tok->type != JSMN_PRIMITIVE && tok->type != JSMN_STRING) return fallback;
    char buf[64];
    int len = tok->end - tok->start;
    if (len <= 0 || len >= (int)sizeof(buf)) return fallback;
    memcpy(buf, json + tok->start, (size_t)len);
    buf[len] = '\0';
    return atof(buf);
}

static void write_json_string(FILE* f, const char* s) {
    fputc('"', f);
    for (const char* p = s; *p; p++) {
        switch (*p) {
            case '"': fputs("\\\"", f); break;
            case '\\': fputs("\\\\", f); break;
            case '\n': fputs("\\n", f); break;
            case '\r': fputs("\\r", f); break;
            case '\t': fputs("\\t", f); break;
            default: fputc(*p, f); break;
        }
    }
    fputc('"', f);
}

void save_data_init(SaveData* data) {
    data->sceneId = 0;
    data->dialogIndex = 0;
    data->dialogChar = 0;
    data->selectedChoice = 0;
    data->musicVolume = 1.0;
    data->textSpeed = 60.0;
    data->fullscreen = false;
    flags_init(&data->flags);
}

void save_data_free(SaveData* data) {
    flags_free(&data->flags);
}

bool save_game_to_file(const char* path, const SaveData* data) {
    FILE* f = fopen(path, "w");
    if (!f) return false;

    fprintf(f, "{\n");
    fprintf(f, "  \"sceneId\": %d,\n", data->sceneId);
    fprintf(f, "  \"dialogIndex\": %d,\n", data->dialogIndex);
    fprintf(f, "  \"dialogChar\": %d,\n", data->dialogChar);
    fprintf(f, "  \"selectedChoice\": %d,\n", data->selectedChoice);
    fprintf(f, "  \"settings\": {\n");
    fprintf(f, "    \"musicVolume\": %.3f,\n", data->musicVolume);
    fprintf(f, "    \"textSpeed\": %.3f,\n", data->textSpeed);
    fprintf(f, "    \"fullscreen\": %s\n", data->fullscreen ? "true" : "false");
    fprintf(f, "  },\n");
    fprintf(f, "  \"flags\": {");
    for (int i = 0; i < data->flags.count; i++) {
        if (i > 0) fprintf(f, ", ");
        write_json_string(f, data->flags.entries[i].key);
        fprintf(f, ": %.3f", data->flags.entries[i].value);
    }
    fprintf(f, "}\n");
    fprintf(f, "}\n");

    fclose(f);
    return true;
}

bool load_game_from_file(const char* path, SaveData* outData, char* err, int errSize) {
    if (!FileExists(path)) {
        if (err && errSize > 0) snprintf(err, (size_t)errSize, "Save not found: %s", path);
        return false;
    }

    char* json = LoadFileText(path);
    if (!json) {
        if (err && errSize > 0) snprintf(err, (size_t)errSize, "Failed to load save: %s", path);
        return false;
    }

    jsmn_parser parser;
    jsmn_init(&parser);
    int tokenCap = 256;
    jsmntok_t* tokens = malloc(sizeof(jsmntok_t) * tokenCap);
    int count = jsmn_parse(&parser, json, (unsigned int)strlen(json), tokens, tokenCap);
    while (count == JSMN_ERROR_NOMEM) {
        tokenCap *= 2;
        tokens = realloc(tokens, sizeof(jsmntok_t) * tokenCap);
        jsmn_init(&parser);
        count = jsmn_parse(&parser, json, (unsigned int)strlen(json), tokens, tokenCap);
    }

    bool ok = count > 0 && tokens[0].type == JSMN_OBJECT;
    if (!ok) {
        if (err && errSize > 0) snprintf(err, (size_t)errSize, "Invalid save file: %s", path);
        free(tokens);
        UnloadFileText(json);
        return false;
    }

    int idx = 1;
    for (int i = 0; i < tokens[0].size; i++) {
        jsmntok_t* key = &tokens[idx];
        int valIdx = idx + 1;
        if (jsoneq(json, key, "sceneId")) outData->sceneId = token_int(json, &tokens[valIdx], 0);
        else if (jsoneq(json, key, "dialogIndex")) outData->dialogIndex = token_int(json, &tokens[valIdx], 0);
        else if (jsoneq(json, key, "dialogChar")) outData->dialogChar = token_int(json, &tokens[valIdx], 0);
        else if (jsoneq(json, key, "selectedChoice")) outData->selectedChoice = token_int(json, &tokens[valIdx], 0);
        else if (jsoneq(json, key, "settings") && tokens[valIdx].type == JSMN_OBJECT) {
            int cursor = valIdx + 1;
            for (int s = 0; s < tokens[valIdx].size; s++) {
                jsmntok_t* skey = &tokens[cursor];
                int svalIdx = cursor + 1;
                if (jsoneq(json, skey, "musicVolume")) outData->musicVolume = token_double(json, &tokens[svalIdx], outData->musicVolume);
                else if (jsoneq(json, skey, "textSpeed")) outData->textSpeed = token_double(json, &tokens[svalIdx], outData->textSpeed);
                else if (jsoneq(json, skey, "fullscreen")) {
                    int len = tokens[svalIdx].end - tokens[svalIdx].start;
                    if (len == 4 && strncmp(json + tokens[svalIdx].start, "true", 4) == 0) outData->fullscreen = true;
                    if (len == 5 && strncmp(json + tokens[svalIdx].start, "false", 5) == 0) outData->fullscreen = false;
                }
                cursor = svalIdx + skip_token(tokens, svalIdx);
            }
        }
        else if (jsoneq(json, key, "flags") && tokens[valIdx].type == JSMN_OBJECT) {
            flags_clear(&outData->flags);
            int cursor = valIdx + 1;
            for (int fidx = 0; fidx < tokens[valIdx].size; fidx++) {
                jsmntok_t* fkey = &tokens[cursor];
                int fvalIdx = cursor + 1;
                char keyBuf[128];
                int klen = fkey->end - fkey->start;
                if (klen > 0 && klen < (int)sizeof(keyBuf)) {
                    memcpy(keyBuf, json + fkey->start, (size_t)klen);
                    keyBuf[klen] = '\0';
                    double val = token_double(json, &tokens[fvalIdx], 0.0);
                    flags_set(&outData->flags, keyBuf, val);
                }
                cursor = fvalIdx + skip_token(tokens, fvalIdx);
            }
        }
        idx = valIdx + skip_token(tokens, valIdx);
    }

    free(tokens);
    UnloadFileText(json);
    return true;
}
