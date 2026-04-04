#include "audio.h"
#include <stdio.h>

AudioCache gAudioCache = {0};

void InitializeAudioSystem(void) {
    InitAudioDevice();
    SetMasterVolume(1.0f);
}

void InitializeAudioCache(AudioCache *cache) {
    if (!IsAudioDeviceReady()) {
        printf("Warning: Audio device not initialized\n");
        return;
    }

    cache->soundEnabled = true;
    cache->musicEnabled = true;
    cache->masterVolume = 1.0f;
    cache->sfxVolume = 0.8f;
    cache->musicVolume = 0.6f;

    // Load sound effects (with error checking)
    if (FileExists("assets/sounds/build.wav")) {
        cache->buildSound = LoadSound("assets/sounds/build.wav");
    } else {
        printf("Warning: build.wav not found\n");
    }

    if (FileExists("assets/sounds/remove.wav")) {
        cache->removeSound = LoadSound("assets/sounds/remove.wav");
    } else {
        printf("Warning: remove.wav not found\n");
    }

    if (FileExists("assets/sounds/age_up.wav")) {
        cache->ageUpSound = LoadSound("assets/sounds/age_up.wav");
    } else {
        printf("Warning: age_up.wav not found\n");
    }

    // Load background music
    if (FileExists("assets/music/background.wav")) {
        cache->backgroundMusic = LoadMusicStream("assets/music/background.wav");
        cache->backgroundMusic.looping = true;
    } else {
        printf("Warning: background.wav not found\n");
    }

    if (FileExists("assets/music/battle.wav")) {
        cache->battleMusic = LoadMusicStream("assets/music/battle.wav");
        cache->battleMusic.looping = true;
    } else {
        printf("Warning: battle.wav not found\n");
    }

    cache->initialized = true;
}

void UnloadAudioCache(AudioCache *cache) {
    if (!cache->initialized) return;

    UnloadSound(cache->buildSound);
    UnloadSound(cache->removeSound);
    UnloadSound(cache->ageUpSound);
    UnloadMusicStream(cache->backgroundMusic);
    UnloadMusicStream(cache->battleMusic);

    cache->initialized = false;
}

// Sound effects with volume control
void PlayBuildSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.buildSound, gAudioCache.sfxVolume * gAudioCache.masterVolume);
    PlaySound(gAudioCache.buildSound);
}

void PlayRemoveSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.removeSound, gAudioCache.sfxVolume * gAudioCache.masterVolume * 0.8f);
    PlaySound(gAudioCache.removeSound);
}

void PlayAgeUpSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.ageUpSound, gAudioCache.sfxVolume * gAudioCache.masterVolume);
    PlaySound(gAudioCache.ageUpSound);
}

void PlayHarvestSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.buildSound, gAudioCache.sfxVolume * gAudioCache.masterVolume * 0.5f);
    PlaySound(gAudioCache.buildSound);
}

void PlayPopSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.removeSound, gAudioCache.sfxVolume * gAudioCache.masterVolume * 0.6f);
    PlaySound(gAudioCache.removeSound);
}

void PlayErrorSound(void) {
    if (!gAudioCache.soundEnabled || !IsAudioDeviceReady()) return;
    SetSoundVolume(gAudioCache.removeSound, gAudioCache.sfxVolume * gAudioCache.masterVolume * 0.7f);
    PlaySound(gAudioCache.removeSound);
}

// Music control
void PlayBackgroundMusic(void) {
    if (!gAudioCache.musicEnabled || !IsAudioDeviceReady()) return;
    if (IsMusicStreamPlaying(gAudioCache.backgroundMusic)) return;
    
    PlayMusicStream(gAudioCache.backgroundMusic);
    SetMusicVolume(gAudioCache.backgroundMusic, gAudioCache.musicVolume * gAudioCache.masterVolume);
}

void PlayBattleMusic(void) {
    if (!gAudioCache.musicEnabled || !IsAudioDeviceReady()) return;
    
    StopBackgroundMusic();
    PlayMusicStream(gAudioCache.battleMusic);
    SetMusicVolume(gAudioCache.battleMusic, gAudioCache.musicVolume * gAudioCache.masterVolume);
}

void StopBackgroundMusic(void) {
    if (!IsAudioDeviceReady()) return;
    StopMusicStream(gAudioCache.backgroundMusic);
    StopMusicStream(gAudioCache.battleMusic);
}

void SetGameMusicVolume(float volume) {
    gAudioCache.musicVolume = volume < 0 ? 0 : (volume > 1 ? 1 : volume);
    if (IsAudioDeviceReady()) {
        SetMusicVolume(gAudioCache.backgroundMusic, gAudioCache.musicVolume * gAudioCache.masterVolume);
        SetMusicVolume(gAudioCache.battleMusic, gAudioCache.musicVolume * gAudioCache.masterVolume);
    }
}

void SetGameSFXVolume(float volume) {
    gAudioCache.sfxVolume = volume < 0 ? 0 : (volume > 1 ? 1 : volume);
}

void SetGameMasterVolume(float volume) {
    gAudioCache.masterVolume = volume < 0 ? 0 : (volume > 1 ? 1 : volume);
    if (IsAudioDeviceReady()) {
        SetMasterVolume(gAudioCache.masterVolume);
    }
}

void ToggleSound(void) {
    gAudioCache.soundEnabled = !gAudioCache.soundEnabled;
}

void ToggleMusic(void) {
    gAudioCache.musicEnabled = !gAudioCache.musicEnabled;
    if (gAudioCache.musicEnabled) {
        PlayBackgroundMusic();
    } else {
        StopBackgroundMusic();
    }
}
