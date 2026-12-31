# B3-Core Virtual Tonewheel Organ

Implementasi dari [`prd.md`](prd.md) — model DSP tonewheel organ (Hammond B-3/C-3)
plus simulasi Leslie 122, dalam C++17. Tidak ada sample library; seluruh suara
dihasilkan secara real-time.

## Struktur

```
Source/Core/       DSP murni, tidak bergantung pada JUCE (C++17)
  TonewheelTable.h   91 frekuensi asli dari gear ratio Hammond (1200 RPM)
  TonewheelEngine.h  91 osilator sine free-running + crosstalk
  Organ.h            orchestrator: 3 manual, drawbar, foldback, percussion,
                     key click, scanner vibrato, preamp, crossover, Leslie, reverb
  ParameterBank.h    parameter atomik + MIDI CC map (lock-free)
  Presets.h          6 preset pabrik
Source/Plugin/     JUCE AudioProcessor + editor (VST3 / AU / Standalone)
Source/CLI/        offline renderer + self-test (bisa dijalankan tanpa JUCE)
Installer/Windows/ skrip NSIS + helper CMake untuk installer Windows
CMakeLists.txt     build plugin (FetchContent JUCE 8) + CLI + test + installer
```

## Build & Verifikasi

### Tanpa JUCE (DSP core + CLI)

```bash
g++ -std=c++17 -O2 -ISource/Core \
    Source/Core/*.cpp Source/CLI/main.cpp -o b3core-cli
./b3core-cli                       # jalankan 19 self-test DSP
./b3core-cli --render demo.wav 3   # render WAV stereo 3 detik
```

Atau dengan CMake:

```bash
cmake -S . -B build -DB3CORE_BUILD_PLUGIN=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

### Plugin VST3 / AU / Standalone

Butuh CMake ≥ 3.22, compiler C++17, dan dependensi pengembangan JUCE untuk
platform Anda (Linux: ALSA, X11, freetype, fontconfig, curl; macOS: Xcode +
command line tools).

```bash
cmake -S . -B build -DB3CORE_BUILD_PLUGIN=ON
cmake --build build --config Release
```

Produk build ada di `build/B3CorePlugin_artefacts/Release/`
(`VST3/B3-Core.vst3`, `Standalone/B3-Core.exe`).

### Installer Windows (NSIS)

Prasyarat tambahan: **NSIS 3.x** (`makensis.exe`, https://nsis.sourceforge.io/).
CMake akan mencarinya di `PATH` dan folder instalasi NSIS yang umum, atau bisa
ditentukan eksplisit dengan `-DMAKENSIS_EXECUTABLE="C:\Program Files (x86)\NSIS\makensis.exe"`.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
      -DB3CORE_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build --config Release --target B3CoreInstaller
```

Hasil: `build\B3-Core-0.1.0-Win64-Setup.exe` (file tunggal, ± beberapa MB).
`-DB3CORE_COPY_PLUGIN_AFTER_BUILD=OFF` opsional — mencegah build membutuhkan
hak admin saat JUCE menyalin plugin ke folder sistem; installer yang dihasilkan
tetap akan meminta elevasi admin saat dijalankan.

Installer memasang:

| Komponen | Lokasi |
| --- | --- |
| Plugin VST3 | `C:\Program Files\Common Files\VST3\B3-Core.vst3` |
| Aplikasi Standalone | `C:\Program Files\B3Core\B3-Core\B3-Core.exe` (dapat diubah saat install) |
| Pintasan Start Menu | `B3-Core` (termasuk Uninstall) |

Mendukung uninstall lewat *Apps & Features*, install senyap (`/S`),
override folder (`/D=C:\...`), dan pilihan bahasa Inggris / Indonesia.
Setelah install, lakukan *rescan* plugin di DAW agar VST3 terdeteksi.

Alternatif tanpa instalasi lokal: workflow GitHub Actions
`.github/workflows/windows-installer.yml` membangun installer pada `windows-2022`
(VS 2022) dan mengunggahnya sebagai artefak (jalankan via *Run workflow* atau push tag `v*`).

## Fitur yang sudah diimplementasikan

- **Tonewheel engine**: 91 wheel free-running dengan frekuensi gear-ratio asli
  (toggle ke equal temperament), foldback otomatis, crosstalk/leakage.
- **9 drawbar × 3 manual**: Upper/Ch1, Lower/Ch2, Pedal/Ch3 (16' + 8'), mode
  split keyboard, smoothing parameter (tanpa zipper noise).
- **Artikulasi**: key click (noise burst 2–5 ms, level adjustable), harmonic
  percussion (single-trigger, normal/soft, fast/slow, 2nd/3rd, mencuri drawbar
  1' sesuai sirkuit asli).
- **Scanner vibrato/chorus**: 6 posisi V1–V3/C1–C2–C3, delay line termodulasi
  ~6.8 Hz, independent per manual.
- **Leslie 122**: tube overdrive asimetris, crossover Linkwitz-Riley 800 Hz,
  dua rotor dengan inersia, AM + Doppler + low-pass dinamis, mic distance &
  stereo spread, reverb Schroeder.
- **UI**: panel walnut skeuomorphik, drawbar/rocker custom, rotor indicator,
  preset browser (Jazz/Gospel/Rock/Ballad/Percussive/Pad), zoom 75–200%,
  resizable, high-DPI.
- **MIDI Learn**: klik kanan control mana pun → CC berikutnya yang diterima
  dipetakan; mapping disimpan di state DAW bersama seluruh parameter.
- **State**: APVTS + child `MIDIMAP`, save/recall otomatis di proyek DAW.

## Catatan build di environment ini

Environment tempat kode ini dibuat hanya memiliki `g++` tanpa CMake/JUCE/header
pengembangan audio, sehingga layer plugin (VST3/AU) tidak dapat dikompilasi di
sini. Layer DSP sudah dikompilasi, diuji (19/19 pass), dan di-benchmark:

- 4-note chord, 9 drawbar, 48 kHz: ~4% dari budget real-time.
- 30-note stress chord: ~7.6% dari budget real-time.

Angka tersebut belum termasuk overhead host JUCE/DAW.

## Belum diverifikasi

- `pluginval` / validasi VST3-AU (butuh environment build JUCE + macOS untuk AU).
- Kompilasi plugin & installer NSIS di Windows (environment pengembangan ini Linux).
- Uji kompatibilitas di DAW (Ableton, Cubase, FL Studio, Logic, Reaper).
- Tanda tangan / notarisasi AU.
