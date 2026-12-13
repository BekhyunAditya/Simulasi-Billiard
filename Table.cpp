#include "Table.h"
#include "Assets.h"
#include "UiDraw.h"
#include "Config.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
float dot(sf::Vector2f a, sf::Vector2f b) { return a.x * b.x + a.y * b.y; }
float lengthSq(sf::Vector2f v) { return dot(v, v); }
sf::Vector2f normalized(sf::Vector2f v) {
    const float len = std::sqrt(lengthSq(v));
    return len > 1e-6f ? v / len : sf::Vector2f(0.f, 0.f);
}
}

Table::Table() {
    bounds = sf::FloatRect({cfg::tableX, cfg::tableY}, {cfg::tableWidth, cfg::tableHeight});
    buildPockets();
}

// Lubang dibangun dari pivot di UJUNG LUAR lubang (lihat Config.h): pusat lubang =
// pivot + arah tumbuh x radius. Lubang sudut tumbuh diagonal ke arah felt, lubang
// tengah tumbuh tegak lurus ke arah felt. Dengan begitu mengubah scale tidak membuat
// lubang lepas dari pinggir meja.
void Table::buildPockets() {
    const sf::FloatRect frame = frameRect();
    const float s = frame.size.x / cfg::tableImageWidth;
    const auto img = [&](float x, float y) { return frame.position + sf::Vector2f(x * s, y * s); };
    const float W = cfg::tableImageWidth, H = cfg::tableImageHeight;
    const float baseRadius = cfg::pocketImageDiameter * .5f * s;
    const float r = cfg::ballRadius;
    const float x0 = bounds.position.x, y0 = bounds.position.y;
    const float x1 = x0 + bounds.size.x, y1 = y0 + bounds.size.y, xm = (x0 + x1) / 2.f;

    struct Spec { sf::Vector2f pivot, grow, feltPoint; bool corner; };
    const Spec specs[6] = {
        {img(cfg::cornerPivotX, cfg::cornerPivotTop), {1.f, 1.f}, {x0, y0}, true},
        {img(W / 2.f, cfg::sidePivotTop), {0.f, 1.f}, {xm, y0}, false},
        {img(W - cfg::cornerPivotX, cfg::cornerPivotTop), {-1.f, 1.f}, {x1, y0}, true},
        {img(cfg::cornerPivotX, H - cfg::cornerPivotBottom), {1.f, -1.f}, {x0, y1}, true},
        {img(W / 2.f, H - cfg::sidePivotBottom), {0.f, -1.f}, {xm, y1}, false},
        {img(W - cfg::cornerPivotX, H - cfg::cornerPivotBottom), {-1.f, -1.f}, {x1, y1}, true},
    };

    pockets.clear();
    pocketInfo.clear();
    pocketRadius = 0.f;
    for (const Spec& spec : specs) {
        Pocket p;
        p.corner = spec.corner;
        p.radius = baseRadius * (spec.corner ? cfg::cornerPocketScale : cfg::sidePocketScale);
        p.center = spec.pivot + spec.grow * p.radius;
        p.toFelt = spec.corner ? normalized(spec.feltPoint - p.center) : sf::Vector2f(0.f, spec.grow.y);
        // Mulut lubang: kanal dari sedikit di dalam felt sampai melewati pusat lubang.
        // Lebarnya mengikuti ukuran lubang; dikurangi radius bola karena ini ruang pusat bola.
        const float mouth = spec.corner ? cfg::cornerMouthFactor : cfg::sideMouthFactor;
        p.mouthAxis = -p.toFelt;
        p.mouthOrigin = spec.feltPoint;
        p.mouthHalfWidth = std::max(0.f, p.radius * mouth - r);
        p.mouthU0 = -3.f * r;
        p.mouthU1 = dot(p.center - spec.feltPoint, p.mouthAxis) + p.radius;
        pockets.push_back(p.center);
        pocketInfo.push_back(p);
        pocketRadius = std::max(pocketRadius, p.radius * cfg::pocketCaptureFactor);
    }
}

float Table::captureRadius(std::size_t index) const {
    return pocketInfo[index].radius * cfg::pocketCaptureFactor;
}

bool Table::isPointInPocket(sf::Vector2f point, float margin) const {
    for (std::size_t i = 0; i < pocketInfo.size(); ++i) {
        const float limit = captureRadius(i) + margin;
        if (lengthSq(point - pocketInfo[i].center) < limit * limit) return true;
    }
    return false;
}

bool Table::isBallInPocket(const Ball& ball) const {
    return isPointInPocket(ball.position);
}

// Area yang boleh ditempati pusat bola = felt (dikurangi radius bola) digabung dengan
// enam kanal mulut lubang. Bila pusat bola keluar dari semuanya, bola didorong ke titik
// terdekat di area itu; arah dorongan menjadi normal pantulan (bantalan atau rahang lubang).
bool Table::constrainBall(sf::Vector2f& position, float radius, sf::Vector2f& normal) const {
    const float left = bounds.position.x + radius;
    const float right = bounds.position.x + bounds.size.x - radius;
    const float top = bounds.position.y + radius;
    const float bottom = bounds.position.y + bounds.size.y - radius;
    sf::Vector2f best(std::clamp(position.x, left, right), std::clamp(position.y, top, bottom));
    if (best == position) return false;
    float bestDistance = lengthSq(best - position);

    for (const Pocket& p : pocketInfo) {
        if (p.mouthHalfWidth <= 0.f) continue;
        const sf::Vector2f side(-p.mouthAxis.y, p.mouthAxis.x);
        const sf::Vector2f rel = position - p.mouthOrigin;
        const float u = dot(rel, p.mouthAxis), v = dot(rel, side);
        const float cu = std::clamp(u, p.mouthU0, p.mouthU1);
        const float cv = std::clamp(v, -p.mouthHalfWidth, p.mouthHalfWidth);
        if (cu == u && cv == v) return false;   // di dalam mulut lubang: bebas lewat
        const sf::Vector2f projected = p.mouthOrigin + p.mouthAxis * cu + side * cv;
        const float distance = lengthSq(projected - position);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = projected;
        }
    }
    normal = normalized(best - position);
    position = best;
    return true;
}

sf::FloatRect Table::frameRect() const {
    return {{cfg::tableFrameX, cfg::tableFrameY}, {cfg::tableFrameWidth, cfg::tableFrameHeight}};
}

void Table::render(sf::RenderTarget& target) const {
    if (const sf::Texture* tex = assets::texture(assets::table)) {
        assets::drawStretched(target, *tex, frameRect());
        renderPockets(target);
        return;
    }
    renderFallback(target);
}

// ---------------------------------------------------------------------
// Gambar meja bawaan yang meniru desain, dipakai selama meja.png belum ada.
// Ukuran dari mockup dikalikan 0.9375 (skala desain -> layar).
// ---------------------------------------------------------------------
namespace {
constexpr float k = 0.9375f;
const sf::Color cream(253, 230, 195);
const sf::Color salmon(255, 148, 106);
const sf::Color yellow(252, 193, 50);
const sf::Color cushion(96, 152, 96);
const sf::Color cushionShadow(66, 88, 62);
const sf::Color felt(158, 192, 138);

void star(sf::RenderTarget& target, sf::Vector2f center, float size, sf::Color color) {
    sf::ConvexShape shape;
    shape.setPointCount(8);
    for (int i = 0; i < 8; ++i) {
        const float a = i * 3.14159265f / 4.f - 3.14159265f / 2.f;
        const float r = (i % 2 == 0) ? size : size * 0.28f;
        shape.setPoint(static_cast<std::size_t>(i), center + sf::Vector2f(std::cos(a), std::sin(a)) * r);
    }
    shape.setFillColor(color);
    target.draw(shape);
}

void pocket(sf::RenderTarget& target, sf::Vector2f center, float radius) {
    sf::CircleShape hole(radius);
    hole.setOrigin({radius, radius});
    hole.setPosition(center);
    hole.setFillColor(sf::Color(52, 72, 60));
    target.draw(hole);
    const float inner = radius * 0.86f;
    hole.setRadius(inner);
    hole.setOrigin({inner, inner});
    hole.setPosition(center + sf::Vector2f(radius * 0.1f, radius * 0.12f));
    hole.setFillColor(sf::Color(8, 10, 10));
    target.draw(hole);
}
}

void Table::renderFallback(sf::RenderTarget& target) const {
    const sf::FloatRect frame = frameRect();
    const float fx = frame.position.x, fy = frame.position.y;
    const float fw = frame.size.x, fh = frame.size.y;
    const float x = bounds.position.x, y = bounds.position.y;
    const float w = bounds.size.x, h = bounds.size.y;

    // Bingkai oranye.
    ui::roundedRect(target, frame, 40.f * k, salmon);
    const float railTopH = (y - 32.f * k) - fy;              // tinggi rel atas (tanpa bantalan)
    const float railBottomY = y + h + 32.f * k;
    const float railBottomH = fy + fh - railBottomY;
    const float railLeftW = (x - 32.f * k) - fx;
    const float railRightX = x + w + 32.f * k;
    const float railRightW = fx + fw - railRightX;

    // Garis kuning-putih di dekat sudut (rel atas/bawah) dan di tengah rel samping.
    for (const auto& band : {std::pair<float, float>(fy, railTopH),
                             std::pair<float, float>(railBottomY, railBottomH)}) {
        ui::rect(target, {{fx + 130.f * k, band.first}, {54.f * k, band.second}}, yellow);
        ui::rect(target, {{fx + 184.f * k, band.first}, {58.f * k, band.second}}, sf::Color::White);
        ui::rect(target, {{fx + fw - 247.f * k, band.first}, {58.f * k, band.second}}, sf::Color::White);
        ui::rect(target, {{fx + fw - 189.f * k, band.first}, {54.f * k, band.second}}, yellow);
    }
    const float midY = y + h / 2.f;
    for (const auto& band : {std::pair<float, float>(fx, railLeftW),
                             std::pair<float, float>(railRightX, railRightW)}) {
        ui::rect(target, {{band.first, midY - 94.f * k}, {band.second, 55.f * k}}, yellow);
        ui::rect(target, {{band.first, midY - 39.f * k}, {band.second, 65.f * k}}, sf::Color::White);
        ui::rect(target, {{band.first, midY + 26.f * k}, {band.second, 57.f * k}}, yellow);
    }

    // Sudut dan bagian tengah berwarna krem (di sekitar lubang).
    const float corner = 145.f * k;
    for (const sf::Vector2f c : {sf::Vector2f(fx, fy), sf::Vector2f(fx + fw - corner, fy),
                                 sf::Vector2f(fx, fy + fh - corner),
                                 sf::Vector2f(fx + fw - corner, fy + fh - corner)})
        ui::roundedRect(target, {c, {corner, corner}}, 40.f * k, cream);
    const float midW = 175.f * k;
    ui::roundedRect(target, {{x + w / 2.f - midW / 2.f, fy}, {midW, railTopH + 20.f * k}}, 30.f * k, cream);
    ui::roundedRect(target, {{x + w / 2.f - midW / 2.f, railBottomY - 20.f * k}, {midW, railBottomH + 20.f * k}},
                    30.f * k, cream);

    // Bintang di rel.
    for (const float sx : {x + w * 0.264f, x + w * 0.727f}) {
        star(target, {sx, fy + railTopH / 2.f}, 13.f * k, cream);
        star(target, {sx, railBottomY + railBottomH / 2.f}, 13.f * k, cream);
    }
    for (const float sy : {y + h * 0.225f, y + h * 0.75f}) {
        star(target, {fx + railLeftW / 2.f, sy}, 13.f * k, cream);
        star(target, {railRightX + railRightW / 2.f, sy}, 13.f * k, cream);
    }

    // Bantalan hijau, bayangan, lalu felt.
    const float band = 32.f * k;
    ui::rect(target, {{x - band, y - band}, {w + 2.f * band, h + 2.f * band}}, cushion);
    const float shade = 15.f * k;
    ui::rect(target, {{x - shade, y - shade}, {w + 2.f * shade, h + 2.f * shade}}, cushionShadow);
    ui::rect(target, bounds, felt);

    // Garis head string dan penanda hijau kecil di bantalan kiri.
    ui::rect(target, {{x + w * 0.2304f, y}, {1.f, h}}, sf::Color(235, 245, 225, 150));
    ui::rect(target, {{x - shade, y + h * 0.46f}, {shade, 11.f * k}}, sf::Color(20, 230, 60));

    // Lubang: posisi dan ukuran sama dengan fisika (lihat buildPockets()).
    renderPockets(target);
}

// lubang_meja.png digambar di tiap lubang, diputar supaya sisi terangnya (kiri bawah
// pada gambar asli) menghadap ke felt, seperti di acuan_meja.png.
void Table::renderPockets(sf::RenderTarget& target) const {
    const sf::Texture* tex = assets::texture(assets::pocket);
    for (const Pocket& p : pocketInfo) {
        if (!tex) {
            pocket(target, p.center, p.radius);
            continue;
        }
        sf::Sprite sprite(*tex);
        const sf::Vector2f size(tex->getSize());
        sprite.setOrigin(size / 2.f);
        sprite.setScale({2.f * p.radius / size.x, 2.f * p.radius / size.y});
        sprite.setRotation(sf::radians(std::atan2(p.toFelt.y, p.toFelt.x)) - sf::degrees(135.f));
        sprite.setPosition(p.center);
        target.draw(sprite);
    }
}
