#pragma once
#include <stdbool.h>
#include "flags.h"

typedef struct {
    int sceneId;
    int dialogIndex;
    int dialogChar;
    int selectedChoice;
    double musicVolume;
    double textSpeed;
    bool fullscreen;
    FlagStore flags;
} SaveData;

void save_data_init(SaveData* data);
void save_data_free(SaveData* data);

bool save_game_to_file(const char* path, const SaveData* data);
bool load_game_from_file(const char* path, SaveData* outData, char* err, int errSize);
