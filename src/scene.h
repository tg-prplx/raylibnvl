#pragma once
#include <stdbool.h>

typedef struct {
    char* text;
    int nextSceneId;
    char* scriptPath;
} Choice;

typedef struct {
    char* heroName;
    char** dialog;
    int dialogCount;
    char* imagePath;
    char* musicPath;
    char* scriptPath;
    Choice* choices;
    int choiceCount;
} Scene;

void scene_init(Scene* scn);
void scene_free(Scene* scn);
bool scene_load_from_file(Scene* scn, const char* path, char* err, int errSize);
bool scene_load_from_id(Scene* scn, const char* baseDir, int id, char* err, int errSize);
void scene_add_choice(Scene* scn, const char* text, int nextSceneId, const char* scriptPath);
void scene_clear_choices(Scene* scn);
