#include "AudioManager.h"
#include <cstdio>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

static std::string resolveAssetPath(const std::string &rel)
{
    for (const auto &prefix : {std::string("../assets/"), std::string("assets/")})
    {
        std::string full = prefix + rel;
        if (fs::exists(full))
            return full;
    }
    return "assets/" + rel;
}

void AudioManager::init()
{
    InitAudioDevice();

    // Load BGM
    std::string bgmPath = resolveAssetPath("audio/bgm.mp3");
    if (fs::exists(bgmPath))
    {
        bgm_ = LoadMusicStream(bgmPath.c_str());
        bgm_.looping = true;
        musicLoaded_ = true;
        SetMusicVolume(bgm_, bgmVolume);
        PlayMusicStream(bgm_);
        printf("BGM loaded: %s\n", bgmPath.c_str());
    }
    else
    {
        printf("BGM not found at: %s\n", bgmPath.c_str());
    }

    // Load SFX with extension fallback for flexibility.
    // Priority keeps low-latency PCM first, then compressed formats.
    auto loadSoundWithFallback = [this](const std::string &name, const std::string &baseRelNoExt)
    {
        const std::vector<std::string> exts = {".wav", ".mp3", ".ogg"};
        for (const auto &ext : exts)
        {
            std::string rel = baseRelNoExt + ext;
            std::string full = resolveAssetPath(rel);
            if (fs::exists(full))
            {
                loadSound(name, rel);
                return;
            }
        }

        printf("SFX not found [%s]: tried %s.wav/.mp3/.ogg\n",
               name.c_str(), baseRelNoExt.c_str());
    };

    loadSoundWithFallback("click", "audio/click");
    loadSoundWithFallback("match", "audio/match");
    loadSoundWithFallback("explosion", "audio/explosion");
    loadSoundWithFallback("win", "audio/win");
    loadSoundWithFallback("lose", "audio/lose");
}

void AudioManager::loadSound(const std::string &name, const std::string &rel)
{
    std::string path = resolveAssetPath(rel);
    if (fs::exists(path))
    {
        Sound s = LoadSound(path.c_str());
        SetSoundVolume(s, sfxVolume);
        sounds_[name] = s;
        printf("SFX loaded [%s]: %s\n", name.c_str(), path.c_str());
    }
    else
    {
        printf("SFX not found [%s]: %s\n", name.c_str(), path.c_str());
    }
}

void AudioManager::update()
{
    if (musicLoaded_)
    {
        UpdateMusicStream(bgm_);
    }
}

void AudioManager::shutdown()
{
    if (musicLoaded_)
    {
        StopMusicStream(bgm_);
        UnloadMusicStream(bgm_);
    }
    for (auto &[name, s] : sounds_)
    {
        UnloadSound(s);
    }
    CloseAudioDevice();
}

void AudioManager::playSFX(const std::string &name)
{
    auto it = sounds_.find(name);
    if (it != sounds_.end())
    {
        PlaySound(it->second);
    }
}

void AudioManager::playBGM()
{
    if (musicLoaded_ && !IsMusicStreamPlaying(bgm_))
    {
        PlayMusicStream(bgm_);
    }
}

void AudioManager::stopBGM()
{
    if (musicLoaded_)
        StopMusicStream(bgm_);
}

void AudioManager::applyBGMVolume()
{
    if (musicLoaded_)
        SetMusicVolume(bgm_, bgmVolume);
}

void AudioManager::applySFXVolume()
{
    for (auto &[name, s] : sounds_)
    {
        SetSoundVolume(s, sfxVolume);
    }
}
