#pragma once
#include <SFML/Audio.hpp>
#include <string>
#include <vector>

// =====================================================================
//  SUARA
//  File ada di folder assets/audio/ (disalin dari folder music/):
//    - Billiards_Music_Soundtrack_Gamezer_Flashgames.mp3 : musik latar (diulang terus)
//    - sfx_pukul.wav      : stik memukul bola putih dan bola beradu dengan bola
//    - sfx_bola_masuk.wav : bola masuk lubang lalu menggelinding di rel
//  (sfx asli berformat .mp4/AAC yang tidak bisa dibaca SFML, jadi diubah ke .wav.)
//  Volume Master / Musik / SFX (0..100) disimpan di file pengaturan_audio.txt.
// =====================================================================
namespace audiofile {
inline const std::string music = "Billiards_Music_Soundtrack_Gamezer_Flashgames.mp3";
inline const std::string hit = "sfx_pukul.wav";
inline const std::string pocket = "sfx_bola_masuk.wav";
inline const std::string settings = "pengaturan_audio.txt";
}

class AudioManager {
public:
    enum Channel { Master = 0, Music = 1, Sfx = 2 };

    AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Volume tiap kanal 0..100. Volume efektif = Master x kanal.
    float volume(Channel channel) const { return volumes[channel]; }
    void setVolume(Channel channel, float value);
    void save() const;

    // strength 0..1 (power pukulan / kerasnya tumbukan).
    void playCueStrike(float strength);
    void playBallHit(float strength);
    void playPocket();

private:
    float volumes[3] = {100.f, 60.f, 100.f};
    sf::Music music;
    bool musicLoaded = false;
    sf::SoundBuffer hitBuffer, pocketBuffer;
    std::vector<sf::Sound> hitVoices, pocketVoices;   // beberapa suara boleh berbunyi bersamaan
    std::size_t nextHit = 0, nextPocket = 0;

    void load();
    void applyMusicVolume();
    float sfxGain() const;   // 0..1
    void play(std::vector<sf::Sound>& voices, std::size_t& next, float volume, float pitch);
};
