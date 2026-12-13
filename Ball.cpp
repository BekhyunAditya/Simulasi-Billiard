#include "Ball.h"
#include "Config.h"
#include "Assets.h"
#include <algorithm>
#include <cmath>
#include <string>

sf::Color ballColorForId(int id) {
    switch ((id - 1) % 8 + 1) {
        case 1: return sf::Color(247, 201, 36);  // kuning
        case 2: return sf::Color(40, 106, 207);  // biru
        case 3: return sf::Color(215, 59, 54);   // merah
        case 4: return sf::Color(126, 62, 162);  // ungu
        case 5: return sf::Color(238, 133, 42);  // oranye
        case 6: return sf::Color(49, 152, 79);   // hijau
        case 7: return sf::Color(125, 67, 44);   // cokelat
        default: return sf::Color::Black;
    }
}

Ball::Ball(int id, BallType type, sf::Vector2f startPos)
    : id(id), type(type), position(startPos), velocity(0.f, 0.f), rollVelocity(0.f, 0.f),
      radius(cfg::ballRadius), isActive(true) {
    shape.setRadius(radius);
    shape.setOrigin({radius, radius});
    shape.setPosition(position);
    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(sf::Color(20, 25, 29));
    if (type == WHITE || type == STRIPE) shape.setFillColor(sf::Color(247, 247, 245));
    else if (type == EIGHT) shape.setFillColor(sf::Color(28, 28, 33));
    else shape.setFillColor(ballColorForId(id));
    resetOrientation();
}

void Ball::resetOrientation() {
    // Angka menghadap ke atas, diputar sedikit berbeda tiap bola supaya rack terlihat alami.
    const float a = static_cast<float>((id * 47) % 360) * 3.14159265f / 180.f;
    const float c = std::cos(a), s = std::sin(a);
    const float r[9] = {c, -s, 0.f, s, c, 0.f, 0.f, 0.f, 1.f};
    std::copy(r, r + 9, orientation);
}

// Posisi gambar (shape) disinkronkan hanya di render(), supaya fisika
// cukup mengubah position/velocity.
void Ball::update(float dt) {
    position += velocity * dt;

    // Putar bola sesuai putarannya (rollVelocity = kecepatan titik sentuh akibat putaran).
    // Tanpa slip: omega = (w.y, -w.x, 0) / r. Bola yang meluncur tanpa putaran tidak berputar.
    const float wx = rollVelocity.y / radius, wy = -rollVelocity.x / radius;
    const float rate = std::sqrt(wx * wx + wy * wy);
    const float angle = rate * dt;
    if (angle < 1e-6f) return;
    const float kx = wx / rate, ky = wy / rate;   // sumbu putar (kz = 0)
    const float c = std::cos(angle), s = std::sin(angle), t = 1.f - c;
    // Rumus Rodrigues untuk sumbu (kx, ky, 0).
    const float rot[9] = {t * kx * kx + c, t * kx * ky,     s * ky,
                          t * kx * ky,     t * ky * ky + c, -s * kx,
                          -s * ky,         s * kx,          c};
    float out[9];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            out[i * 3 + j] = rot[i * 3] * orientation[j] + rot[i * 3 + 1] * orientation[3 + j] +
                             rot[i * 3 + 2] * orientation[6 + j];
    // Ortonormalkan ulang (Gram-Schmidt pada kolom) supaya galat tidak menumpuk.
    float* m = out;
    auto col = [&](int j) { return sf::Vector3f(m[j], m[3 + j], m[6 + j]); };
    auto setCol = [&](int j, sf::Vector3f v) { m[j] = v.x; m[3 + j] = v.y; m[6 + j] = v.z; };
    auto norm = [](sf::Vector3f v) { const float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); return v / l; };
    sf::Vector3f x = norm(col(0));
    sf::Vector3f y = col(1);
    y = norm(y - x * (x.x * y.x + x.y * y.y + x.z * y.z));
    const sf::Vector3f z(x.y * y.z - x.z * y.y, x.z * y.x - x.x * y.z, x.x * y.y - x.y * y.x);
    setCol(0, x); setCol(1, y); setCol(2, z);
    std::copy(out, out + 9, orientation);
}

void Ball::applyFriction(float slideDecel, float rollDecel, float dt) {
    const sf::Vector2f slip = velocity - rollVelocity;
    const float slipSpeed = std::sqrt(slip.x * slip.x + slip.y * slip.y);
    if (slipSpeed > 1.f) {
        // Meluncur: gesekan memperlambat bola dan menambah putaran sampai keduanya sama.
        // Untuk bola pejal, selisihnya berkurang 3,5 x 
        // gesekan luncur (2/7 dari laju, 5/7 dari putaran).
        const float reduce = 3.5f * slideDecel * dt;
        if (reduce >= slipSpeed) {
            velocity -= slip * (2.f / 7.f);
            rollVelocity = velocity;
        } else {
            const sf::Vector2f dir = slip / slipSpeed;
            velocity -= dir * (slideDecel * dt);
            rollVelocity += dir * (2.5f * slideDecel * dt);
        }
        return;
    }
    // Menggelinding: hambatan gulir kecil, putaran mengikuti laju.
    const float speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y);
    if (speed > 0.f) velocity *= std::max(speed - rollDecel * dt, 0.f) / speed;
    rollVelocity = velocity;
}

namespace {
// Warna diambil dari gambar bola desain (bola_1.png ... bola_15.png).
struct BallPalette { sf::Color base, shade; };
BallPalette paletteFor(int id) {
    switch (id == 0 ? 0 : (id - 1) % 8 + 1) {
        case 1: return {{253, 193, 47}, {236, 157, 70}};
        case 2: return {{18, 118, 254}, {14, 90, 210}};
        case 3: return {{252, 73, 89}, {214, 52, 82}};
        case 4: return {{144, 74, 227}, {112, 60, 200}};
        case 5: return {{255, 147, 105}, {234, 100, 47}};
        case 6: return {{35, 184, 137}, {28, 150, 118}};
        case 7: return {{209, 53, 83}, {176, 40, 70}};
        case 8: return {{49, 48, 51}, {30, 29, 32}};
        default: return {{253, 243, 223}, {214, 206, 198}};   // bola putih / bagian putih stripe
    }
}
const sf::Color cream(253, 240, 214);
const sf::Color numberInk(32, 46, 119);

using Vec3 = sf::Vector3f;
Vec3 rotate(const float* m, Vec3 p) {
    return {m[0] * p.x + m[1] * p.y + m[2] * p.z, m[3] * p.x + m[4] * p.y + m[5] * p.z,
            m[6] * p.x + m[7] * p.y + m[8] * p.z};
}
void quad(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Vector2f d, sf::Color col) {
    for (const sf::Vector2f& p : {a, b, c, a, c, d}) va.append(sf::Vertex{p, col});
}
// Potongan permukaan bola (4 titik koordinat badan, panjang 1): diputar sesuai orientasi,
// dipotong pada bidang z = 0 (hanya sisi yang menghadap penonton, z <= 0), lalu
// diproyeksikan ke layar. Dengan begitu bagian belakang bola tidak pernah tergambar.
void surfaceQuad(sf::VertexArray& va, const float* m, const Vec3 (&body)[4], sf::Vector2f center, float r,
                 sf::Color col) {
    Vec3 in[4];
    bool anyFront = false;
    for (int i = 0; i < 4; ++i) { in[i] = rotate(m, body[i]); anyFront = anyFront || in[i].z <= 0.f; }
    if (!anyFront) return;
    Vec3 out[8];
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = in[i], q = in[(i + 1) % 4];
        const bool pIn = p.z <= 0.f, qIn = q.z <= 0.f;
        if (pIn) out[count++] = p;
        if (pIn != qIn) out[count++] = p + (q - p) * (p.z / (p.z - q.z));
    }
    for (int i = 1; i + 1 < count; ++i)
        for (const Vec3& p : {out[0], out[i], out[i + 1]})
            va.append(sf::Vertex{center + sf::Vector2f(p.x, p.y) * r, col});
}
}

// Bola 3D ringan dengan gaya yang sama seperti gambar bola datar (bola_*.png):
// bayangan di meja (kanan bawah), bulan sabit gelap tegas di kanan bawah, kilau
// berbentuk kacang di kiri atas, lingkaran angka krem dengan angka navy.
// Yang ikut berputar hanya sabuk stripe dan lingkaran angka; cahaya dan bayangan tetap.
void Ball::renderRolling(sf::RenderWindow& window, const sf::Font& font) const {
    const float r = radius;
    const sf::Vector2f c = position;
    const BallPalette pal = paletteFor(id);
    const BallPalette white = paletteFor(0);
    const bool striped = type == STRIPE;
    constexpr float pi = 3.14159265f;
    constexpr int segments = 40;

    // 1) Bayangan bola di meja (hitam 55%, bergeser ke kanan bawah).
    sf::CircleShape shadow(r, segments);
    shadow.setOrigin({r, r});
    shadow.setPosition(c + sf::Vector2f(r * .13f, r * .16f));
    shadow.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(shadow);

    sf::VertexArray va(sf::PrimitiveType::Triangles);
    // 2) Dasar bola (bola stripe: krem-putih).
    const sf::Color baseColor = striped ? white.base : pal.base;
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.f * pi * i / segments, a1 = 2.f * pi * (i + 1) / segments;
        for (const sf::Vector2f& p : {c, c + sf::Vector2f(std::cos(a0), std::sin(a0)) * r,
                                      c + sf::Vector2f(std::cos(a1), std::sin(a1)) * r})
            va.append(sf::Vertex{p, baseColor});
    }
    // 3) Sabuk warna bola stripe: pita di sekitar "khatulistiwa" bola (sumbu badan y).
    if (striped) {
        constexpr float halfBand = .52f;   // setengah lebar sabuk, seperti di gambar bola stripe
        constexpr int bands = 6;
        for (int i = 0; i < segments; ++i) {
            const float p0 = 2.f * pi * i / segments, p1 = 2.f * pi * (i + 1) / segments;
            for (int k = 0; k < bands; ++k) {
                const float t0 = -halfBand + 2.f * halfBand * k / bands;
                const float t1 = -halfBand + 2.f * halfBand * (k + 1) / bands;
                const auto at = [&](float phi, float t) {
                    const float q = std::sqrt(1.f - t * t);
                    return Vec3(std::cos(phi) * q, t, std::sin(phi) * q);
                };
                const Vec3 body[4] = {at(p0, t0), at(p1, t0), at(p1, t1), at(p0, t1)};
                surfaceQuad(va, orientation, body, c, r, pal.base);
            }
        }
    }
    // 4) Lingkaran angka krem di dua kutub (depan (0,0,-1) dan belakang (0,0,1)).
    constexpr float capAngle = .472f;   // jari-jari lingkaran angka = 0,455 x radius bola
    const Vec3 poles[2] = {{0.f, 0.f, -1.f}, {0.f, 0.f, 1.f}};
    const Vec3 rights[2] = {{1.f, 0.f, 0.f}, {-1.f, 0.f, 0.f}};
    for (int pole = 0; pole < 2 && type != WHITE; ++pole) {
        const Vec3 n = poles[pole], e1 = rights[pole], e2(0.f, 1.f, 0.f);
        if (rotate(orientation, n).z > .5f) continue;   // seluruhnya di belakang
        constexpr int rings = 2, capSegs = 28;
        for (int k = 0; k < rings; ++k) {
            const float a0 = capAngle * k / rings, a1 = capAngle * (k + 1) / rings;
            for (int i = 0; i < capSegs; ++i) {
                const float f0 = 2.f * pi * i / capSegs, f1 = 2.f * pi * (i + 1) / capSegs;
                const auto at = [&](float a, float f) {
                    return n * std::cos(a) + (e1 * std::cos(f) + e2 * std::sin(f)) * std::sin(a);
                };
                const Vec3 body[4] = {at(a0, f0), at(a1, f0), at(a1, f1), at(a0, f1)};
                surfaceQuad(va, orientation, body, c, r, cream);
            }
        }
    }
    window.draw(va);

    // 5) Angka navy, ditempel datar di lingkaran angka (memendek & berputar mengikuti bola).
    if (type != WHITE) {
        sf::Text number(font, std::to_string(id), 40);
        const auto b = number.getLocalBounds();
        number.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
        const float scale = std::min(r * .5f / std::max(b.size.y, 1.f), r * .7f / std::max(b.size.x, 1.f));
        for (int pole = 0; pole < 2; ++pole) {
            const Vec3 n = rotate(orientation, poles[pole]);
            if (n.z > -.3f) continue;   // terlalu miring / di belakang
            const Vec3 e1 = rotate(orientation, rights[pole]), e2 = rotate(orientation, {0.f, 1.f, 0.f});
            const float alpha = std::clamp((-n.z - .3f) / .3f, 0.f, 1.f);
            number.setFillColor(sf::Color(numberInk.r, numberInk.g, numberInk.b, static_cast<std::uint8_t>(255 * alpha)));
            const sf::Vector2f at = c + sf::Vector2f(n.x, n.y) * r;
            const sf::Transform t(e1.x * scale, e2.x * scale, at.x,
                                  e1.y * scale, e2.y * scale, at.y,
                                  0.f, 0.f, 1.f);
            window.draw(number, sf::RenderStates(t));
        }
    }

    // 6) Bulan sabit gelap di kanan bawah: area antara lingkaran bola dan lingkaran yang
    //    digeser ke kiri atas (seperti gambar datar). Warna tembus pandang supaya sabuk
    //    dan lingkaran angka ikut tergelapkan.
    {
        const sf::Vector2f offset(-r * .075f, -r * .075f);
        const float inner = r * .955f;
        sf::VertexArray crescent(sf::PrimitiveType::Triangles);
        const sf::Color shade(110, 40, 120, 78);
        const auto innerDistance = [&](sf::Vector2f u) {
            const float uo = u.x * offset.x + u.y * offset.y;
            const float disc = uo * uo - (offset.x * offset.x + offset.y * offset.y) + inner * inner;
            return std::min(r, uo + std::sqrt(std::max(disc, 0.f)));
        };
        for (int i = 0; i < segments; ++i) {
            const float a0 = 2.f * pi * i / segments, a1 = 2.f * pi * (i + 1) / segments;
            const sf::Vector2f u0(std::cos(a0), std::sin(a0)), u1(std::cos(a1), std::sin(a1));
            const float t0 = innerDistance(u0), t1 = innerDistance(u1);
            if (t0 >= r - .05f && t1 >= r - .05f) continue;
            quad(crescent, c + u0 * t0, c + u0 * r, c + u1 * r, c + u1 * t1, shade);
        }
        window.draw(crescent);
    }

    // 7) Bola putih: cincin tepi cokelat muda seperti gambar bola putih.
    if (type == WHITE) {
        const float t = std::max(1.2f, r * .07f);
        sf::CircleShape ring(r - t, segments);
        ring.setOrigin({r - t, r - t});
        ring.setPosition(c);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(t);
        ring.setOutlineColor(sf::Color(226, 196, 170));
        window.draw(ring);
    }

    // 8) Kilau berbentuk kacang di kiri atas: dua elips miring, luar lebih tipis.
    const sf::Color glowColor = type == WHITE ? sf::Color(255, 255, 255) : cream;
    const auto gloss = [&](sf::Vector2f at, float a, float b, std::uint8_t alpha) {
        sf::CircleShape e(a, 24);
        e.setOrigin({a, a});
        e.setScale({1.f, b / a});
        e.setRotation(sf::degrees(-42.f));
        e.setPosition(c + at * r);
        e.setFillColor(sf::Color(glowColor.r, glowColor.g, glowColor.b, alpha));
        window.draw(e);
    };
    gloss({-.45f, -.46f}, r * .34f, r * .17f, 115);
    gloss({-.51f, -.50f}, r * .19f, r * .10f, 125);
}

void Ball::render(sf::RenderWindow& window, const sf::Font& font) {
    if (!isActive) return;
    if (cfg::rollingBalls) {
        renderRolling(window, font);
        return;
    }
    // Pakai gambar bola_<nomor>.png bila ada (digambar seukuran diameter bola).
    if (const sf::Texture* tex = assets::texture(assets::ballFile(id))) {
        assets::drawBall(window, *tex, position, radius);
        return;
    }
    shape.setPosition(position);
    window.draw(shape);
    if (type == WHITE) return;

    if (type == STRIPE) {
        // Sabuk warna yang tetap berada dalam siluet bola.
        sf::RectangleShape belt({radius * 1.66f, radius * 0.75f});
        belt.setOrigin({radius * 0.83f, radius * 0.375f});
        belt.setPosition(position);
        belt.setFillColor(ballColorForId(id));
        window.draw(belt);
    }
    const float diskRadius = radius * 0.62f;
    sf::CircleShape labelDisk(diskRadius);
    labelDisk.setOrigin({diskRadius, diskRadius});
    labelDisk.setPosition(position);
    labelDisk.setFillColor(sf::Color::White);
    window.draw(labelDisk);

    // Angka dua digit memakai huruf lebih kecil agar tetap di dalam cakram.
    const unsigned fontSize =
        static_cast<unsigned>(std::round(radius * (id >= 10 ? 0.7f : 0.85f)));
    sf::Text number(font, std::to_string(id), fontSize);
    number.setFillColor(sf::Color(22, 24, 30));
    const auto bounds = number.getLocalBounds();
    number.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                      bounds.position.y + bounds.size.y / 2.f});
    number.setPosition(position);
    window.draw(number);
}
