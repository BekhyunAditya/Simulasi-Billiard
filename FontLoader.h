#pragma once
#include <SFML/Graphics.hpp>
#include <fstream>
#include <stdexcept>
#include <string>

// Font utama: Rubik One. Bila tidak ada, game memakai DejaVu Sans.
inline void loadGameFont(sf::Font& font) {
    const std::string names[] = {"RubikOne-Regular.ttf", "DejaVuSans.ttf"};
    for (const auto& name : names) {
        const std::string paths[] = {
            "assets/" + name,
#ifdef BILLIARD_ASSET_DIR
            std::string(BILLIARD_ASSET_DIR) + "/" + name,
#endif
        };
        for (const auto& path : paths) {
            if (std::ifstream(path).good() && font.openFromFile(path)) return;
        }
    }
    throw std::runtime_error("Font tidak ditemukan. Jalankan game dari folder yang berisi assets/RubikOne-Regular.ttf.");
}
