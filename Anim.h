#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <map>

// Fungsi animasi kecil. Semuanya hanya menghitung angka (posisi, skala, alpha),
// jadi ringan: tidak ada gambar tambahan atau efek shader.
namespace anim {

inline float clamp01(float t) { return std::clamp(t, 0.f, 1.f); }

// Bergerak halus menuju target; speed makin besar = makin cepat.
inline float approach(float value, float target, float speed, float dt) {
    return value + (target - value) * (1.f - std::exp(-speed * dt));
}

inline float easeOutCubic(float t) {
    const float u = 1.f - clamp01(t);
    return 1.f - u * u * u;
}

// Sedikit melewati target lalu kembali (efek "pop").
inline float easeOutBack(float t) {
    t = clamp01(t);
    constexpr float c1 = 1.70158f, c3 = c1 + 1.f;
    const float u = t - 1.f;
    return 1.f + c3 * u * u * u + c1 * u * u;
}

// Memantul di akhir, seperti bola jatuh.
inline float easeOutBounce(float t) {
    t = clamp01(t);
    constexpr float n = 7.5625f, d = 2.75f;
    if (t < 1.f / d) return n * t * t;
    if (t < 2.f / d) { t -= 1.5f / d; return n * t * t + .75f; }
    if (t < 2.5f / d) { t -= 2.25f / d; return n * t * t + .9375f; }
    t -= 2.625f / d;
    return n * t * t + .984375f;
}

// Nilai hover tiap tombol (0 = diam, 1 = kursor di atas), berubah halus.
class Hover {
public:
    void update(int id, bool hovered, float dt) {
        float& v = values[id];
        v = approach(v, hovered ? 1.f : 0.f, 14.f, dt);
    }
    float operator()(int id) const {
        const auto it = values.find(id);
        return it == values.end() ? 0.f : it->second;
    }
private:
    std::map<int, float> values;
};

// View yang memperbesar/memperkecil gambar sebesar `scale` dengan titik `pivot` tetap
// di tempat. Dipakai untuk animasi panel muncul.
inline sf::View scaledView(const sf::RenderTarget& target, sf::Vector2f pivot, float scale) {
    sf::View view = target.getDefaultView();
    const sf::Vector2f screenCenter = view.getCenter();
    view.setSize(view.getSize() / scale);
    view.setCenter(pivot - (pivot - screenCenter) / scale);
    return view;
}

} // namespace anim
