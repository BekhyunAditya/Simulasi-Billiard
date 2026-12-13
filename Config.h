#pragma once

// Semua ukuran dan konstanta permainan dikumpulkan di sini supaya mudah disetel.
// Tata letak mengikuti desain mockup: area permainan desain (1424 x 960) diskalakan
// ke window 1400 x 900 dengan rumus
//   x_layar = 33 + (x_desain - 88) * 0.9375
//   y_layar =      (y_desain - 320) * 0.9375
namespace cfg {

// ---- Layar ----
constexpr unsigned screenWidth = 1400u;
constexpr unsigned screenHeight = 900u;
constexpr float screenWidthF = 1400.f;
constexpr float screenHeightF = 900.f;

// ---- Gambar meja (meja.png) ----
// Semua ukuran di gambar meja ditulis dalam piksel GAMBAR ACUAN 5417 x 2980
// (acuan_meja.png). File meja.png boleh berukuran lain asal rasionya sama, karena
// yang dipakai hanya pecahannya (x / 5417, y / 2980).
constexpr float tableImageWidth = 5417.f;
constexpr float tableImageHeight = 2980.f;

// Kotak tempat meja.png digambar di layar (tengahnya sama dengan meja lama).
constexpr float tableFrameWidth = 1128.f;
constexpr float tableFrameHeight = tableFrameWidth * tableImageHeight / tableImageWidth;   // +-620,5
constexpr float tableFrameX = 691.f - tableFrameWidth / 2.f;                                 // 127
constexpr float tableFrameY = 524.f - tableFrameHeight / 2.f;                                // +-213,7
constexpr float tableImageScale = tableFrameWidth / tableImageWidth;                          // px layar per px acuan

// Felt (kain hijau di dalam bantalan) pada gambar acuan: x 378..5039, y 389..2620.
constexpr float feltLeft = 378.f / tableImageWidth;
constexpr float feltTop = 389.f / tableImageHeight;
constexpr float feltWidth = (5039.f - 378.f) / tableImageWidth;
constexpr float feltHeight = (2620.f - 389.f) / tableImageHeight;

// ---- Area bermain (felt hijau di dalam bantalan) ----
// Ini batas fisika: bola memantul di sini, kecuali di mulut lubang (lihat Table.cpp).
constexpr float tableX = tableFrameX + feltLeft * tableFrameWidth;       // sisi kiri felt (+-205,7)
constexpr float tableY = tableFrameY + feltTop * tableFrameHeight;       // sisi atas felt (+-294,7)
constexpr float tableWidth = feltWidth * tableFrameWidth;                // +-970,6
constexpr float tableHeight = feltHeight * tableFrameHeight;             // +-464,6
constexpr float pxPerCm = tableWidth / 230.f;      // panjang meja tetap dianggap 230 cm
constexpr float railThickness = 14.f;              // hanya dipakai gambar meja bawaan lama

// ---- Ukuran bola ----
// Desain memakai bola besar ala arcade (diameter sekitar 30 px).
constexpr float ballRadius = 15.f;

// ---- Lubang (lubang_meja.png) ----
// Di acuan_meja.png lubang berdiameter 309 px (+-2,1x diameter bola, seperti meja
// biliar pada umumnya: mulut lubang sudut +-2x bola, lubang tengah sedikit lebih lebar).
//
// UBAH UKURAN LUBANG DI SINI. 1.0 = sama dengan acuan; 1.2 = 20% lebih besar (lebih
// mudah masuk); 0.85 = lebih kecil (lebih sulit). Disarankan 0.75 .. 1.6.
// Titik scale (pivot) ada di UJUNG LUAR lubang, bukan di tengahnya:
//   - lubang sudut  : pivot di pojok luar kotak lubang, lubang membesar ke arah felt (diagonal)
//   - lubang tengah : pivot di tengah tepi luar meja, lubang membesar ke bawah / ke atas
// Jadi saat diperbesar lubang tetap menempel di pinggir meja dan mulutnya makin
// menjorok ke felt. Fisika (radius masuk dan lebar mulut lubang) ikut menyesuaikan.
constexpr float cornerPocketScale = 1.0f;
constexpr float sidePocketScale = 1.0f;
constexpr float pocketImageDiameter = 309.f;          // diameter lubang di gambar acuan (scale 1)
// Titik pivot lubang di gambar acuan (pojok luar kotak lubang / tengah tepi meja).
constexpr float cornerPivotX = 50.f;                  // jarak dari tepi kiri (dan kanan) gambar
constexpr float cornerPivotTop = 42.f;                // jarak dari tepi atas gambar
constexpr float cornerPivotBottom = 52.f;             // jarak dari tepi bawah gambar
constexpr float sidePivotTop = 0.f;                   // lubang tengah atas menempel di tepi atas
constexpr float sidePivotBottom = 0.f;                // lubang tengah bawah menempel di tepi bawah
// Lebar mulut lubang (celah di bantalan yang bisa dilewati bola) dibanding diameter lubang.
// Diukur dari meja.png: kanal sudut +-325 px, celah tengah +-376 px.
constexpr float cornerMouthFactor = 1.05f;
constexpr float sideMouthFactor = 1.22f;
// Bola jatuh bila pusatnya sudah masuk sejauh ini dari radius lubang (1 = tepi lubang).
constexpr float pocketCaptureFactor = 0.95f;

// ---- Posisi awal ----
constexpr float headSpotRatio = 0.21f;             // bola putih di sebelah kiri garis head string
constexpr float footSpotRatio = 0.63f;             // puncak rack, sesuai posisi di desain
// Rack rapat seperti 8 Ball Pool / biliar sungguhan: bola hampir bersentuhan (celah 0,6 px).
// Rack renggang (seperti mockup) membuat energi break hanya lari ke dua bola sudut.
constexpr float rackGap = 0.6f;
constexpr float rackRowStep = 2.f * ballRadius + rackGap;          // antar bola dalam satu kolom
constexpr float rackColumnStep = rackRowStep * 0.8660254f;         // antar kolom (sqrt(3)/2)
constexpr float rackFramePadding = 2.1f;                           // jarak segitiga rak.png ke bola (x radius)

// ---- Fisika ----
// Model biliar nyata (yang juga ditiru 8 Ball Pool): setelah dipukul bola MELUNCUR
// (gesekan luncur besar) sampai berputar alami, lalu MENGGELINDING (hambatan gulir kecil).
// Koefisien dari nilai umum perlengkapan biliar (Dr. Dave Alciatore, pooltool):
//   restitusi bola-bola 0,92-0,98 | restitusi bantalan 0,6-0,9 |
//   gesekan luncur kain 0,15-0,4 (tipikal 0,2) | hambatan gulir kain 0,005-0,015.
// Skala: panjang felt = meja 9 kaki (2,54 m).
constexpr float physicsStep = 1.f / 240.f;         // langkah simulasi
constexpr float maxFrameTime = 0.05f;              // batas dt per frame
constexpr float pxPerMeter = tableWidth / 2.54f;   // +-376 px per meter
constexpr float gravity = 9.81f * pxPerMeter;      // px/s^2
constexpr float slidingFriction = 0.2f;            // bola-kain saat meluncur
constexpr float rollingFriction = 0.015f;          // bola-kain saat menggelinding
constexpr float ballRestitution = 0.95f;           // tumbukan bola dengan bola
constexpr float cushionRestitution = 0.80f;        // pantulan bantalan
constexpr float stopSpeed = 1.5f;                  // di bawah ini bola dianggap berhenti (px/s)
constexpr float minShotSpeed = 0.3f * pxPerMeter;  // 0,3 m/s: sentuhan paling pelan
constexpr float maxShotSpeed = 4.5f * pxPerMeter;  // 4,5 m/s: pukulan penuh (break keras)
constexpr float fullChargeSeconds = 1.5f;          // tahan klik di meja: lama untuk power 100%
constexpr float powerDragDistance = 300.f;         // tarik stik power ke bawah sejauh ini = 100%
constexpr bool rollingBalls = true;               // bola di meja tampil menggelinding (3D); false = gambar datar
constexpr float aimMinDistance = 20.f;             // mouse lebih dekat dari ini = bidikan diabaikan

} // namespace cfg
