#pragma once
#include <raylib.h>
#include <string>
#include <unordered_map>

class AudioManager {
public:
    void init();
    void update();
    void shutdown();

    // SFX
    void playSFX(const std::string& name);

    // BGM
    void playBGM();
    void stopBGM();

    // Volumes (0.0 to 1.0)
    float bgmVolume = 0.7f;
    float sfxVolume = 0.8f;

    bool isMusicLoaded() const { return musicLoaded_; }

    void applyBGMVolume();
    void applySFXVolume();

private:
    Music bgm_{};
    bool musicLoaded_ = false;

    std::unordered_map<std::string, Sound> sounds_;

    void loadSound(const std::string& name, const std::string& path);
};
