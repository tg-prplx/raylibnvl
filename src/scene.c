#include "scene.h"
#include "jsmn.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static char* dup_text(const char* src) {
    size_t len = strlen(src);
    char* out = malloc(len + 1);
    memcpy(out, src, len + 1);
    return out;
}

static char* json_unescape(const char* src, int len) {
    char* out = malloc((size_t)len + 1);
    int oi = 0;
    for (int i = 0; i < len; i++) {
        char c = src[i];
        if (c == '\\' && i + 1 < len) {
            i++;
            switch (src[i]) {
                case '"': out[oi++] = '"'; break;
                case '\\': out[oi++] = '\\'; break;
                case '/': out[oi++] = '/'; break;
                case 'b': out[oi++] = '\b'; break;
                case 'f': out[oi++] = '\f'; break;
                case 'n': out[oi++] = '\n'; break;
                case 'r': out[oi++] = '\r'; break;
                case 't': out[oi++] = '\t'; break;
                case 'u':
                    if (i + 4 < len) {
                        i += 4;
                        out[oi++] = '?';
                    }
                    break;
                default:
                    out[oi++] = src[i];
                    break;
            }
        }
        else {
            out[oi++] = c;
        }
    }
    out[oi] = '\0';
    return out;
}

static int jsoneq(const char* json, jsmntok_t* tok, const char* s) {
    int len = tok->end - tok->start;
    return (tok->type == JSMN_STRING && (int)strlen(s) == len &&
            strncmp(json + tok->start, s, (size_t)len) == 0);
}

static char* token_string(const char* json, jsmntok_t* tok) {
    return json_unescape(json + tok->start, tok->end - tok->start);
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

static int find_object_value(const char* json, jsmntok_t* tokens, int objIndex, const char* key) {
    int end = objIndex + skip_token(tokens, objIndex);
    int idx = objIndex + 1;
    while (idx < end) {
        jsmntok_t* keyTok = &tokens[idx];
        idx += skip_token(tokens, idx);
        if (idx >= end) break;
        int valIdx = idx;
        if (jsoneq(json, keyTok, key)) return valIdx;
        idx += skip_token(tokens, valIdx);
    }
    return -1;
}

void scene_init(Scene* scn) {
    scn->heroName = NULL;
    scn->dialog = NULL;
    scn->dialogCount = 0;
    scn->imagePath = NULL;
    scn->musicPath = NULL;
    scn->scriptPath = NULL;
    scn->choices = NULL;
    scn->choiceCount = 0;
}

void scene_clear_choices(Scene* scn) {
    if (!scn) return;
    for (int i = 0; i < scn->choiceCount; i++) {
        free(scn->choices[i].text);
        free(scn->choices[i].scriptPath);
    }
    free(scn->choices);
    scn->choices = NULL;
    scn->choiceCount = 0;
}

void scene_free(Scene* scn) {
    if (!scn) return;
    free(scn->heroName);
    if (scn->dialog) {
        for (int i = 0; i < scn->dialogCount; i++) {
            free(scn->dialog[i]);
        }
        free(scn->dialog);
    }
    free(scn->imagePath);
    free(scn->musicPath);
    free(scn->scriptPath);
    scene_clear_choices(scn);
    scene_init(scn);
}

void scene_add_choice(Scene* scn, const char* text, int nextSceneId, const char* scriptPath) {
    if (!scn || !text) return;
    Choice* next = realloc(scn->choices, sizeof(Choice) * (scn->choiceCount + 1));
    scn->choices = next;
    scn->choices[scn->choiceCount].text = dup_text(text);
    scn->choices[scn->choiceCount].nextSceneId = nextSceneId;
    scn->choices[scn->choiceCount].scriptPath = scriptPath ? dup_text(scriptPath) : NULL;
    scn->choiceCount++;
}

static bool parse_dialog(const char* json, jsmntok_t* tokens, int idx, Scene* scn) {
    jsmntok_t* tok = &tokens[idx];
    if (tok->type == JSMN_STRING) {
        scn->dialog = malloc(sizeof(char*));
        scn->dialog[0] = token_string(json, tok);
        scn->dialogCount = 1;
        return true;
    }
    if (tok->type != JSMN_ARRAY) return false;

    int end = idx + skip_token(tokens, idx);
    scn->dialog = malloc(sizeof(char*) * (tok->size > 0 ? tok->size : 1));
    scn->dialogCount = 0;
    int cursor = idx + 1;
    while (cursor < end) {
        jsmntok_t* item = &tokens[cursor];
        if (item->type == JSMN_STRING) {
            scn->dialog[scn->dialogCount++] = token_string(json, item);
        }
        cursor += skip_token(tokens, cursor);
    }
    return scn->dialogCount > 0;
}

static int parse_choices(const char* json, jsmntok_t* tokens, int idx, Scene* scn) {
    jsmntok_t* tok = &tokens[idx];
    if (tok->type != JSMN_ARRAY) return 0;
    int end = idx + skip_token(tokens, idx);
    int cursor = idx + 1;
    while (cursor < end) {
        jsmntok_t* obj = &tokens[cursor];
        if (obj->type == JSMN_OBJECT) {
            int textIdx = find_object_value(json, tokens, cursor, "text");
            int nextIdx = find_object_value(json, tokens, cursor, "next");
            int scriptIdx = find_object_value(json, tokens, cursor, "script");
            if (textIdx >= 0) {
                char* textStr = token_string(json, &tokens[textIdx]);
                char* scriptStr = NULL;
                if (scriptIdx >= 0 && tokens[scriptIdx].type == JSMN_STRING) {
                    scriptStr = token_string(json, &tokens[scriptIdx]);
                }
                int nextId = -1;
                if (nextIdx >= 0) nextId = token_int(json, &tokens[nextIdx], -1);
                scene_add_choice(scn, textStr, nextId, scriptStr);
                free(textStr);
                free(scriptStr);
            }
        }
        cursor += skip_token(tokens, cursor);
    }
    return scn->choiceCount;
}

static bool parse_scene_tokens(const char* json, jsmntok_t* tokens, int count, Scene* scn) {
    if (count < 1 || tokens[0].type != JSMN_OBJECT) return false;

    int end = skip_token(tokens, 0);
    int idx = 1;
    while (idx < end) {
        jsmntok_t* key = &tokens[idx];
        idx += skip_token(tokens, idx);
        if (idx >= end) break;
        int valIdx = idx;
        if (jsoneq(json, key, "heroName")) {
            free(scn->heroName);
            scn->heroName = token_string(json, &tokens[valIdx]);
        }
        else if (jsoneq(json, key, "dialog")) {
            if (scn->dialog) {
                for (int d = 0; d < scn->dialogCount; d++) free(scn->dialog[d]);
                free(scn->dialog);
                scn->dialog = NULL;
                scn->dialogCount = 0;
            }
            parse_dialog(json, tokens, valIdx, scn);
        }
        else if (jsoneq(json, key, "image")) {
            free(scn->imagePath);
            scn->imagePath = token_string(json, &tokens[valIdx]);
        }
        else if (jsoneq(json, key, "music")) {
            free(scn->musicPath);
            scn->musicPath = token_string(json, &tokens[valIdx]);
        }
        else if (jsoneq(json, key, "script")) {
            free(scn->scriptPath);
            scn->scriptPath = token_string(json, &tokens[valIdx]);
        }
        else if (jsoneq(json, key, "choices")) {
            scene_clear_choices(scn);
            parse_choices(json, tokens, valIdx, scn);
        }
        idx = valIdx + skip_token(tokens, valIdx);
    }
    return true;
}

static char* parse_string_field(const char* json, const char* key) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char* p = strstr(json, pattern);
    if (!p) return NULL;
    p += strlen(pattern);
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p != ':') return NULL;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p != '\"') return NULL;
    p++;
    const char* start = p;
    int esc = 0;
    while (*p) {
        if (!esc && *p == '\"') break;
        if (*p == '\\' && !esc) esc = 1;
        else esc = 0;
        p++;
    }
    if (*p != '\"') return NULL;
    return json_unescape(start, (int)(p - start));
}

static int parse_int_field(const char* json, const char* key, int fallback) {
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char* p = strstr(json, pattern);
    if (!p) return fallback;
    p += strlen(pattern);
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p != ':') return fallback;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    char* endptr = NULL;
    long val = strtol(p, &endptr, 10);
    if (endptr == p) return fallback;
    return (int)val;
}

static bool parse_dialog_simple(const char* json, Scene* scn) {
    char* single = parse_string_field(json, "dialog");
    if (single) {
        scn->dialog = malloc(sizeof(char*));
        scn->dialog[0] = single;
        scn->dialogCount = 1;
        return true;
    }

    const char* p = strstr(json, "\"dialog\"");
    if (!p) return false;
    p = strchr(p, '[');
    if (!p) return false;
    p++;
    scn->dialog = NULL;
    scn->dialogCount = 0;
    while (*p && *p != ']') {
        while (*p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == ',')) p++;
        if (*p == '\"') {
            p++;
            const char* start = p;
            int esc = 0;
            while (*p) {
                if (!esc && *p == '\"') break;
                if (*p == '\\' && !esc) esc = 1;
                else esc = 0;
                p++;
            }
            if (*p == '\"') {
                char* line = json_unescape(start, (int)(p - start));
                scn->dialog = realloc(scn->dialog, sizeof(char*) * (scn->dialogCount + 1));
                scn->dialog[scn->dialogCount++] = line;
            }
        }
        while (*p && *p != ',' && *p != ']') p++;
        if (*p == ',') p++;
    }
    return scn->dialogCount > 0;
}

static void parse_choices_simple(const char* json, Scene* scn) {
    const char* p = strstr(json, "\"choices\"");
    if (!p) return;
    p = strchr(p, '[');
    if (!p) return;
    p++;
    while (*p && *p != ']') {
        while (*p && *p != '{' && *p != ']') p++;
        if (*p != '{') break;
        const char* objStart = p;
        int depth = 0;
        do {
            if (*p == '{') depth++;
            else if (*p == '}') depth--;
            p++;
        } while (*p && depth > 0);
        const char* objEnd = p;
        int len = (int)(objEnd - objStart);
        char* obj = malloc((size_t)len + 1);
        memcpy(obj, objStart, (size_t)len);
        obj[len] = '\0';

        char* text = parse_string_field(obj, "text");
        char* script = parse_string_field(obj, "script");
        int nextId = parse_int_field(obj, "next", -1);
        if (text) {
            scene_add_choice(scn, text, nextId, script);
        }
        free(text);
        free(script);
        free(obj);
        while (*p && *p != ',' && *p != ']') p++;
        if (*p == ',') p++;
    }
}

bool scene_load_from_file(Scene* scn, const char* path, char* err, int errSize) {
    if (!FileExists(path)) {
        if (err && errSize > 0) snprintf(err, (size_t)errSize, "Scene file not found: %s", path);
        return false;
    }
    char* json = LoadFileText(path);
    if (!json) {
        if (err && errSize > 0) snprintf(err, (size_t)errSize, "Failed to load scene: %s", path);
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

    bool ok = false;
    if (count > 0) ok = parse_scene_tokens(json, tokens, count, scn);
    free(tokens);

    if (scn->choiceCount == 0) {
        parse_choices_simple(json, scn);
    }
    if (!ok) {
        parse_choices_simple(json, scn);
        if (!scn->heroName) scn->heroName = parse_string_field(json, "heroName");
        if (!scn->imagePath) scn->imagePath = parse_string_field(json, "image");
        if (!scn->musicPath) scn->musicPath = parse_string_field(json, "music");
        if (!scn->scriptPath) scn->scriptPath = parse_string_field(json, "script");
        if (!scn->dialog || scn->dialogCount == 0) parse_dialog_simple(json, scn);
        ok = scn->dialogCount > 0 || scn->choiceCount > 0;
    }
    if (!ok && err && errSize > 0) snprintf(err, (size_t)errSize, "Invalid scene json: %s", path);

    UnloadFileText(json);
    return ok;
}

bool scene_load_from_id(Scene* scn, const char* baseDir, int id, char* err, int errSize) {
    char path[256];
    if (baseDir && baseDir[0] != '\0') {
        snprintf(path, sizeof(path), "%s/scenes/%d.json", baseDir, id);
    }
    else {
        snprintf(path, sizeof(path), "assets/scenes/%d.json", id);
    }
    return scene_load_from_file(scn, path, err, errSize);
}
