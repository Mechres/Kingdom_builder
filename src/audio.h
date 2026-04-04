#ifndef AUDIO_H
#define AUDIO_H

#include "raylib.h"

typedef struct {
    Sound buildSound;
    Sound removeSound;
    Sound ageUpSound;
    Music backgroundMusic;
    Music battleMusic;
    bool initialized;
    bool soundEnabled;
    bool musicEnabled;
    float masterVolume;
    float sfxVolume;
    float musicVolume;
} AudioCache;

// Initialize audio system
void InitializeAudioSystem(void);
void InitializeAudioCache(AudioCache *cache);
void UnloadAudioCache(AudioCache *cache);

// Sound effects
void PlayBuildSound(void);
void PlayRemoveSound(void);
void PlayAgeUpSound(void);
void PlayHarvestSound(void);
void PlayPopSound(void);
void PlayErrorSound(void);

// Music control
void PlayBackgroundMusic(void);
void PlayBattleMusic(void);
void StopBackgroundMusic(void);
void SetGameMusicVolume(float volume);
void SetGameSFXVolume(float volume);
void SetGameMasterVolume(float volume);
void ToggleSound(void);
void ToggleMusic(void);

// Global audio cache
extern AudioCache gAudioCache;

#endif
