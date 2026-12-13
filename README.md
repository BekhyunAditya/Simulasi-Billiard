# 8 Ball Pool 2D — Mouse Edition (SFML 3.1.0)

Proyek kuliah **C++17 + SFML 3.1.0**, permainan **dua pemain lokal** dengan aturan 8-ball yang disederhanakan. Semua layar utama dikendalikan dengan mouse. Ini adalah **kode sumber** (bukan executable Windows siap pakai); kompilasi diperlukan.

## Revisi 1

- **Meja baru**: `meja.png` (tanpa lubang) + `lubang_meja.png` digambar terpisah di 6 lubang, posisinya mengikuti `acuan_meja.png` (salinan acuan ada di `backup_revisi1/`). Gambar lubang diputar supaya sisi terangnya menghadap felt.
- **Ukuran lubang bisa diubah** di `Config.h`: `cornerPocketScale` (lubang sudut) dan `sidePocketScale` (lubang tengah), 1.0 = acuan, disarankan 0.75–1.6. Titik scale (pivot) ada di **ujung luar** lubang: lubang sudut membesar diagonal ke arah felt, lubang tengah membesar ke arah felt, jadi lubang tetap menempel di pinggir meja. Radius masuk dan lebar mulut lubang ikut menyesuaikan.
- **Fisika mulut lubang** seperti meja biliar pada umumnya: bantalan berlubang di depan setiap lubang, bola bisa masuk kanal menuju lubang dan memantul di rahang lubang (bola yang menyusuri bantalan ke sudut ikut masuk). Diameter lubang ±2,1x diameter bola.
- **Suara** (folder `assets/audio/`, disalin dari `music/`): musik latar `Billiards_Music_Soundtrack_Gamezer_Flashgames.mp3` (diulang), `sfx_pukul` saat stik memukul bola dan saat bola beradu (keras-pelan sesuai tumbukan), `sfx_bola_masuk` saat bola masuk lubang. Kedua sfx asli berformat `.mp4` (AAC) yang tidak didukung SFML, jadi diubah ke `.wav`.
- **Panel Pengaturan** (tombol roda gigi di kanan atas menu dan layar permainan, serta di pojok kiri atas panel jeda): slider **Master / Musik / SFX** 0–100 dan tombol **Kembali**, bergaya panel jeda. Nilai disimpan di `pengaturan_audio.txt`. Bawaan: 100 / 60 / 100.
- **Power stik baru** (seperti 8 Ball Pool): saat ditarik, stik di dalam tabung turun dari atas sementara isi power naik dari dasar tabung di belakang stik; warna kuning (bawah) → oranye → oranye tua (atas) dengan garis segmen, persentase tampil di atas tabung. Saat dilepas stik melesat naik dan isi surut.
- CMake sekarang memakai komponen **SFML Audio** (DLL `sfml-audio-3.dll` ikut disalin ke folder build).

## Desain baru dan asset gambar

Keempat layar (menu, permainan, jeda, hasil) mengikuti mockup dan memakai gambar di `assets/images/` (daftar: `assets/images/BACA_AKU.txt`, nama file: `Assets.h`).

- Latar: `background.png` ditutup warna **#002c44 opacity 80%**. Jeda dan hasil tampil sebagai panel di atas meja yang ditutup **#002c44 opacity 60%**.
- Menu: judul, tombol Mulai Sekarang / Aturan Singkat / Keluar Game, dan meja di kanan dengan rak, bola, dan dua stik. Aturan Singkat tampil di panel.
- Permainan: header Pemain 1 · P1 VS P2 · Pemain 2 (bingkai mint = giliran), stik power di kiri, rel bola di kanan, rak segitiga sampai pukulan pertama, stik berganti sesuai giliran (`stik_p1.png` / `stik_p2.png`).
- Jeda: tombol X / Lanjutkan, Ulangi Pertandingan, Kembali Ke Menu, Keluar Game.
- Hasil: judul, mahkota, label pemenang, tombol Main Lagi dan Kembali Ke Menu. (`ResultState` dihapus; layar hasil sekarang bagian dari `PlayState`.)
- Tombol bergambar sedikit membesar saat kursor di atasnya.
- Font: **Rubik One** (`assets/RubikOne-Regular.ttf`); bila tidak ada, game memakai DejaVu Sans. Rubik One berlisensi SIL Open Font License 1.1; sertakan file `OFL.txt` dari Google Fonts bila game dibagikan.
- Stik: Pemain 1 biru (`stik_p1.png`), Pemain 2 merah (`stik_p2.png`).
- Garis bidik: garis dari bola putih ke bola pertama yang akan dikenai, lingkaran bayangan bola putih di titik tumbukan, garis arah bola sasaran, dan garis arah pantulan bola putih. Bila bidikan mengarah ke bantalan, garis berhenti di bantalan (tanpa garis pantulan). Bila bola pertama adalah bola lawan, atau bola 8 sebelum kelompok sendiri habis (atau bola selain 8 saat target bola 8), garis dan bayangan berwarna merah dengan tanda dilarang (`PlayState::drawAimGuide`, `RuleManager::isLegalFirstTarget`).
- Waktu giliran 30 detik: bingkai kotak pemain aktif berkurang searah jarum jam dan sisa detik tampil di samping kotak (kuning di 10 detik terakhir, merah berkedip di 5 detik terakhir). Waktu berjalan saat pemain membidik atau menaruh bola putih, dan berhenti saat bola bergerak atau game dijeda. Bila habis: foul, giliran lawan dengan ball in hand (`RuleManager::timeOut`).
- Stik power di kiri meja (seperti 8 Ball Pool): makin besar power, stik makin turun dan isi power makin tinggi dari dasar tabung; gradasi tetap kuning (bawah) - oranye - oranye tua (atas) dengan garis segmen. Stik di meja sepanjang 540 px.
- Power bisa diatur dua cara: **tarik stik power di kiri meja ke bawah lalu lepaskan** (seperti 8 Ball Pool; tarik 300 px = 100%, arah bidikan dikunci selama menarik), atau tahan klik di meja (1,5 detik = 100%).
- Fisika: bola meluncur dulu setelah dipukul lalu menggelinding (efek follow/stun alami). Restitusi bola-bola 0,95, bantalan 0,80, gesekan luncur 0,2, hambatan gulir 0,015, kecepatan pukulan 0,3-4,5 m/s, skala meja 9 kaki. Nilai di `Config.h`. Lubang: lihat Revisi 1 (scale lubang dan mulut lubang).
- Bola menggelinding: bola di meja digambar sebagai bola 3D ringan dengan gaya yang sama seperti gambar bola datar (bayangan di meja, bulan sabit gelap kanan bawah, kilau kiri atas, lingkaran angka krem dan angka navy). Sabuk stripe dan angka ikut berputar sesuai putaran bola (orientasi 3D dari fisika), sedangkan cahaya dan bayangan tetap. Di rack angka diputar acak seperti mockup. Matikan dengan `cfg::rollingBalls = false` untuk kembali ke gambar `bola_*.png`. Sejak Revisi 2 bola di rak menu juga 3D; header dan rel masih memakai gambar.
- Rack rapat (bola hampir bersentuhan) seperti 8 Ball Pool, supaya break memecah bola; segitiga `rak.png` menyesuaikan ukurannya.
- Rel bola: bola di rel berdiameter 36 px (saluran ±42 px), tepat di tengah saluran, dan masuk dengan menggelinding mengikuti lengkungan rel.
- Rak (`rak.png`) hanya tampil di awal pertandingan: diam 0,6 detik lalu terangkat ke kanan dan memudar; setelah itu tinggal susunan bola. Pukulan baru bisa dilakukan setelah rak hilang.
- Animasi ringan (hanya mengubah posisi, skala, dan transparansi; definisinya di `Anim.h`):
  - hover tombol halus (membesar 5% dan sedikit lebih terang),
  - menu: judul turun dan melayang pelan, tombol masuk dari kiri satu per satu, meja masuk dari kanan, dua stik maju-mundur pelan,
  - panel jeda / hasil / aturan muncul dengan efek "pop" dan lapisan gelap yang memudar masuk,
  - mahkota muncul setelah panel lalu melayang naik-turun,
  - bola yang masuk lubang mengecil ke pusat lubang, lalu jatuh dan memantul di rel kanan,
  - kotak pemain aktif membesar sebentar saat giliran berganti, bingkai mint berdenyut pelan.

## Perubahan utama

- `MenuState.h/.cpp` dan `UiDraw.h`: menu bergaya biliar, ilustrasi meja, tombol **MULAI BERMAIN / ATURAN SINGKAT / KELUAR** yang bisa diklik, serta layar aturan.
- `Config.h` (baru): satu tempat untuk ukuran window **1400×900**, skala meja **4,5 px/cm** (meja 7 ft = 230×130 cm → 1035×585 px), ukuran bola/lubang, serta konstanta fisika.
- `GameApp.cpp/.h`: judul jendela, antialiasing 4x, ukuran tetap 1400×900 (diambil dari `Config.h`) supaya koordinat klik selaras dengan tampilan.
- `PlayState.h/.cpp`: HUD giliran (banner pemain aktif, kelompok/target, pesan foul), panel dua pemain dengan 7 slot bola yang sudah masuk, indikator power, pratinjau penempatan bola putih, serta kontrol klik untuk menu jeda.
- `RuleManager.h/.cpp`: **open table** — kelompok solid/stripe ditentukan oleh bola sah pertama yang masuk; pesan foul dan status giliran tersedia untuk HUD.
- `Cue.h/.cpp`: arah bidikan mengikuti mouse, garis bidik, dan animasi stik mundur sesuai power.
- `PhysicsEngine.h/.cpp`: kecepatan pukulan dari lamanya tombol ditahan; integrasi bola dengan substep 240 Hz, gesekan, collision bola, pantulan rail, dan deteksi pocket.
- `Table.cpp`: penambahan detail visual tepi meja dan marker berlian.

## Cara bermain — mouse saja

1. Klik **MULAI BERMAIN**.
2. Arahkan kursor ke arah yang ingin dituju bola putih, di dalam area meja. Stik dan garis bidik menunjukkan arah bola.
3. **Tarik stik power di kiri meja ke bawah** (seperti 8 Ball Pool), atau **tahan klik kiri di atas meja** untuk mengisi POWER. Batang power meningkat selama ditahan (hingga **100% setelah 1,5 detik**; dengan menarik stik, 300 px = 100%).
4. **Lepaskan klik kiri di atas meja** untuk memukul bola. Lepaskan di luar meja untuk membatalkan pukulan. Klik sangat singkat menghasilkan pukulan pelan.
5. Tunggu semua bola berhenti sebelum pukulan berikutnya.
6. Jika foul, lawan mendapat **ball in hand**. Gerakkan mouse, lalu klik posisi kosong yang valid (pratinjau hijau) di meja.
7. Klik tombol **JEDA** di kiri atas untuk **Lanjutkan**, **Ulangi Pertandingan**, **Kembali ke Menu**, atau **Keluar Game**. Tombol `P` atau `Esc` tetap tersedia sebagai pintasan opsional.

**Catatan:** power kembali ke 0% saat mouse dilepas. Power 0–100% (dari tarikan stik 0–300 px atau tahan klik 0–1,5 detik) dipetakan linear ke kecepatan awal 0,3–4,5 m/s (±113–1694 piksel/detik).

## Aturan 8-ball sederhana

- **Meja terbuka (open table)**: di awal tidak ada kelompok. Pemain 1 boleh memasukkan bola apa saja kecuali bola 8. Pukulan tanpa foul yang memasukkan *hanya* solid atau *hanya* stripe menetapkan kelompok pemain tersebut (lawan otomatis mendapat sisanya). Jika foul atau solid & stripe masuk bersamaan, meja tetap terbuka.
- Setelah kelompok ditetapkan, sasaran pertama harus bola kelompok sendiri (saat meja masih terbuka, menyentuh bola 8 lebih dulu adalah foul). Ketika seluruh kelompok sudah habis **sebelum** pukulan, sasaran pertama harus **bola 8**.
- Bola kelompok sendiri masuk melalui pukulan sah: giliran tetap. Jika tidak masuk, giliran berpindah.
- **Foul:** bola putih masuk, tidak menyentuh bola objek, salah kelompok pada kontak pertama, atau setelah kontak tidak ada bola masuk ataupun menyentuh bantalan. Foul memberi lawan giliran dan **ball in hand** (bola putih diangkat dari meja sampai pemain menaruhnya).
- Bola 8 harus masuk secara sah setelah seluruh kelompok sendiri habis. Bola 8 masuk terlalu cepat (termasuk saat meja masih terbuka) atau bersama foul: pemain lawan menang.
- Penyederhanaan: tidak ada online multiplayer, peraturan break resmi, call pocket, spin/putaran atau jump shot. Bola yang masuk saat foul tetap dihitung.

## Compile Windows (MinGW GCC 14.2.0 + SFML 3.1.0)

Gunakan MinGW-W64 **x86_64-ucrt-posix-seh GCC 14.2.0** dan paket SFML 3.1.0 **GCC 14.2.0 MinGW (UCRT) 64-bit**, bukan versi Visual Studio. Pastikan `g++`, `mingw32-make`, dan `cmake` tersedia di `PATH`.

1. Unduh SFML dari <https://www.sfml-dev.org/download/sfml/3.1.0/> dan ekstrak, contoh: `C:\SFML-3.1.0`.
2. Ekstrak ZIP game, lalu buka **PowerShell** di folder `BilliardGame` (folder yang berisi `CMakeLists.txt`).
3. Jalankan perintah berikut (sesuaikan lokasi SFML):

```powershell
$env:Path = "C:\Tools\mingw64\bin;C:\Program Files\CMake\bin;$env:Path"
cmake -S . -B build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DSFML_DIR="C:/SFML-3.1.0/lib/cmake/SFML"
cmake --build build-mingw --parallel
.\build-mingw\BilliardGame.exe
```

Jika lokasi `g++` / CMake Anda berbeda, ubah baris `Path` sesuai instalasi Anda. CMake menyalin font `assets/` dan DLL SFML yang digunakan executable ke folder build. Runtime MinGW harus tersedia pada `PATH` saat menjalankan game.

**Alternatif Visual Studio 2022** (gunakan paket SFML 3.1.0 untuk Visual C++ 2022):

```powershell
cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64 -DSFML_DIR="C:/SFML-3.1.0/lib/cmake/SFML"
cmake --build build-msvc --config Release
.\build-msvc\Release\BilliardGame.exe
```

## Uji otomatis

Sesudah compile, dari folder proyek jalankan:

```powershell
ctest --test-dir build-mingw --output-on-failure
```

`tests/RuleTests.cpp` memeriksa aturan foul/giliran/bola 8, tumbukan, scratch, dan fungsi power tahan mouse. **Uji GUI secara manual** karena input mouse/jendela membutuhkan runtime grafis. Jika CMake tidak menemukan SFML, hapus folder build lama, periksa `SFML_DIR`, dan pastikan compiler serta paket SFML benar-benar cocok.

## Lisensi aset

Font DejaVuSans dengan teks lisensi disertakan di `assets/`.

### Bantuan script Windows

Anda juga dapat menjalankan `BUILD_MINGW.bat` dari folder proyek (setelah `cmake`, `g++`, `mingw32-make`, dan `SFML_DIR` sudah benar). File `JALANKAN_GAME.bat` membuka game setelah proses compile berhasil. Jika SFML tidak berada pada `C:\SFML-3.1.0`, sesuaikan baris `SFML_DIR` pada script atau set environment variable sebelum menjalankannya.

### Status pemeriksaan paket ini

- Revisi 1: seluruh file `.cpp` (termasuk `tests/RuleTests.cpp`) dikompilasi ke object dengan header **SFML 3.1.0 asli**, C++17, `-Wall -Wextra -Wshadow`: **tanpa error dan tanpa warning**.
- Revisi 1: posisi/rotasi lubang dibandingkan dengan `acuan_meja.png` dan fisika mulut lubang disimulasikan (scale 0.75–1.6, 3000 pukulan acak per scale: tidak ada bola yang keluar meja atau macet).
- **Belum dijalankan** di revisi 1: build penuh + `ctest` + tampilan GUI dan suara dengan SFML 3.1.0 asli. Jalankan `BUILD_MINGW.bat` lalu `JALANKAN_GAME.bat`.
- Sebelumnya: 37 pemeriksaan aturan lulus dengan stub SFML headless. Window 1400×900 bisa melebihi layar kecil (mis. 1366×768); jika perlu, ubah `screenWidth/screenHeight` di `Config.h` atau gunakan fullscreen dengan `sf::View`.
