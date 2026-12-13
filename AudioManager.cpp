#include "AudioManager.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
constexpr std::size_t hitVoiceCount = 8;      // break bisa memicu banyak tumbukan sekaligus
constexpr std::size_t pocketVoiceCount = 4;

// Mengembalikan path file di assets/audio/, atau string kosong bila tidak ada.
std::string findAudioFile(const std::string& file) {
    const std::string paths[] = {
        "assets/audio/" + file,
#ifdef BILLIARD_ASSET_DIR
        std::string(BILLIARD_ASSET_DIR) + "/audio/" + file,
#endif
    };
    for (const auto& path : paths)
        if (std::ifstream(path).good()) return path;
    std::cerr << "[audio] " << file << " tidak ditemukan, suara ini tidak dimainkan.\n";
    return {};
}

bool loadBuffer(sf::SoundBuffer& buffer, const std::string& file) {
    const std::string path = findAudioFile(file);
    if (path.empty()) return false;
    if (buffer.loadFromFile(path)) return true;
    std::cerr << "[audio] gagal membaca " << path << '\n';
    return false;
}
}

AudioManager::AudioManager() {
    load();
    if (loadBuffer(hitBuffer, audiofile::hit)) {
        hitVoices.reserve(hitVoiceCount);
        for (std::size_t i = 0; i < hitVoiceCount; ++i) hitVoices.emplace_back(hitBuffer);
    }
    if (loadBuffer(pocketBuffer, audiofile::pocket)) {
        pocketVoices.reserve(pocketVoiceCount);
        for (std::size_t i = 0; i < pocketVoiceCount; ++i) pocketVoices.emplace_back(pocketBuffer);
    }
    const std::string musicPath = findAudioFile(audiofile::music);
    if (!musicPath.empty() && music.openFromFile(musicPath)) {
        musicLoaded = true;
        music.setLooping(true);
        applyMusicVolume();
        music.play();
    } else if (!musicPath.empty()) {
        std::cerr << "[audio] gagal membuka musik " << musicPath << '\n';
    }
}

void AudioManager::load() {
    std::ifstream in(audiofile::settings);
    std::string key;
    float value = 0.f;
    while (in >> key >> value) {
        value = std::clamp(value, 0.f, 100.f);
        if (key == "master") volumes[Master] = value;
        else if (key == "musik") volumes[Music] = value;
        else if (key == "sfx") volumes[Sfx] = value;
    }
}

void AudioManager::save() const {
    std::ofstream out(audiofile::settings);
    if (!out) return;
    out << "master " << volumes[Master] << '\n'
        << "musik " << volumes[Music] << '\n'
        << "sfx " << volumes[Sfx] << '\n';
}

void AudioManager::setVolume(Channel channel, float value) {
    volumes[channel] = std::clamp(value, 0.f, 100.f);
    applyMusicVolume();
}

void AudioManager::applyMusicVolume() {
    if (musicLoaded) music.setVolume(volumes[Master] * volumes[Music] / 100.f);
}

float AudioManager::sfxGain() const {
    return volumes[Master] / 100.f * volumes[Sfx] / 100.f;
}

void AudioManager::play(std::vector<sf::Sound>& voices, std::size_t& next, float volume, float pitch) {
    if (voices.empty() || volume <= 0.5f) return;
    // Pakai suara yang sedang diam; bila semua berbunyi, ganti yang paling lama.
    std::size_t chosen = next % voices.size();
    for (std::size_t i = 0; i < voices.size(); ++i) {
        const std::size_t k = (next + i) % voices.size();
        if (voices[k].getStatus() != sf::SoundSource::Status::Playing) { chosen = k; break; }
    }
    next = chosen + 1;
    sf::Sound& voice = voices[chosen];
    voice.stop();
    voice.setVolume(std::clamp(volume, 0.f, 100.f));
    voice.setPitch(pitch);
    voice.play();
}

void AudioManager::playCueStrike(float strength) {
    strength = std::clamp(strength, 0.f, 1.f);
    play(hitVoices, nextHit, 100.f * sfxGain() * (0.35f + 0.65f * strength), 1.f);
}

void AudioManager::playBallHit(float strength) {
    strength = std::clamp(strength, 0.f, 1.f);
    // Tumbukan pelan sedikit lebih rendah nadanya supaya tidak terdengar sama semua.
    play(hitVoices, nextHit, 100.f * sfxGain() * (0.2f + 0.8f * strength), 0.92f + 0.16f * strength);
}

void AudioManager::playPocket() {
    play(pocketVoices, nextPocket, 100.f * sfxGain(), 1.f);
}
