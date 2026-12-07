#include "board.hpp"
#include "../lib/includes.hpp"

Board::~Board() {
    closeAudio();
}

void Board::initAudio() {
    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
    }

    if (audioLoaded) return;

    const char* soundFiles[] = {
        "assets/sounds/stone1.wav",
        "assets/sounds/stone2.wav",
        "assets/sounds/stone3.wav"
    };

    stoneSounds.clear();
    for (const char* file : soundFiles) {
        const char* path = file;
        char altPath[256];
        if (!FileExists(path)) {
            snprintf(altPath, sizeof(altPath), "../%s", file);
            if (FileExists(altPath)) {
                path = altPath;
            }
        }

        if (FileExists(path)) {
            Sound s = LoadSound(path);
            if (s.frameCount > 0) {
                stoneSounds.push_back(s);
            }
        }
    }

    audioLoaded = !stoneSounds.empty();
}

void Board::playStoneSound() {
    if (!audioLoaded || !soundEnabled || soundVolume <= 0.0f || stoneSounds.empty()) return;

    int idx = GetRandomValue(0, static_cast<int>(stoneSounds.size()) - 1);
    Sound sound = stoneSounds[idx];
    
    float pitch = static_cast<float>(GetRandomValue(96, 104)) / 100.0f;
    SetSoundPitch(sound, pitch);
    SetSoundVolume(sound, soundVolume);
    PlaySound(sound);
}

void Board::setSoundEnabled(bool enabled) {
    soundEnabled = enabled;
}

bool Board::isSoundEnabled() const {
    return soundEnabled;
}

void Board::setSoundVolume(float volume) {
    soundVolume = std::clamp(volume, 0.0f, 1.0f);
}

float Board::getSoundVolume() const {
    return soundVolume;
}

void Board::closeAudio() {
    for (auto& s : stoneSounds) {
        UnloadSound(s);
    }
    stoneSounds.clear();
    audioLoaded = false;

    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}
