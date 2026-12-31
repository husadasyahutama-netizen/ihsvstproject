# Product Requirements Document (PRD)

**Nama Produk:** B3-Core Virtual Tonewheel Organ (Working Title)
**Tipe Produk:** Virtual Instrument Audio Plugin (VST3, AU, Standalone)
**Target Platform:** Windows (x64) & macOS (Universal Binary - Intel & Apple Silicon)
**Tech Stack Utama:** C++17/20, JUCE Framework

## 1. Ringkasan Eksekutif (Executive Summary)

B3-Core adalah instrumen virtual (software synthesizer/organ) yang mensimulasikan secara fisik dan matematis (physical/DSP modeling) suara klasik electromechanical tonewheel organ (referensi utama: Hammond B-3 / C-3) beserta kabinet speaker rotari (Leslie 122). Produk ini dirancang agar sangat ringan di CPU, memiliki latensi mendekati nol, autentik secara karakter sonik, dan mendukung kontrol MIDI hardware secara penuh untuk kebutuhan live performance maupun produksi studio.

## 2. Tujuan & Sasaran Produk (Goals & Objectives)

- **Autentisitas Sonik:** Mereproduksi karakteristik khas Hammond B-3 secara akurat, termasuk 91 free-running tonewheels, foldback, key click, harmonic percussion, scanner vibrato/chorus, serta simulasi rotary speaker lengkap dengan efek Doppler dan inersia mekanis.
- **Performa Efisien:** Penggunaan CPU maksimal < 5% pada sesi standar (48 kHz / 128 buffer size) dan ukuran installer kecil (< 50 MB) karena tidak bergantung pada sample library berukuran besar.
- **Alur Kerja Live-Ready:** Pemetaan MIDI CC (MIDI Learn) yang intuitif sehingga musisi dapat langsung menghubungkan MIDI controller (seperti fader fisik untuk drawbar dan sustain pedal untuk kecepatan Leslie).

## 3. Target Pengguna (User Personas)

- **Live Keyboardist / Session Musician:** Membutuhkan instrumen organ yang responsif, ringan dibawa manggung di laptop, dan mudah dikontrol lewat MIDI controller secara real-time.
- **Music Producer / Beatmaker:** Membutuhkan warna suara organ klasik untuk genre Gospel, Jazz, Blues, Rock, Soul, maupun Lo-Fi/Hip-Hop dengan dukungan preset siap pakai.

## 4. Spesifikasi Fungsional & Fitur Utama (Functional Requirements)

### 4.1. Tonewheel Generator Engine (Core DSP)

- **91 Virtual Tonewheels:** Array berisi 91 osilator gelombang sinus (sine wave) yang berjalan terus-menerus (free-running phase) untuk meniru roda gigi mekanis yang berputar konstan.
- **Authentic Gear-Ratio Tuning:** Frekuensi tiap tonewheel menggunakan rasio roda gigi asli Hammond (sedikit menyimpang dari 12-TET equal temperament standar) dengan opsi toggle ke Pure Equal Temperament.
- **Crosstalk / Leakage (Opsional):** Simulasi kebocoran sinyal antar tonewheel yang berdekatan untuk nuansa vintage yang lebih organik.

### 4.2. Drawbars & Manual Configuration

- **9 Harmonic Drawbars:** Kontrol gain 9 tingkat (0–8) untuk registrasi standar:
  - Sub-harmonik: 16' (Cokelat), 5 1/3' (Cokelat)
  - Fundamental & Oktaf: 8' (Putih), 4' (Putih), 2' (Putih), 1' (Putih)
  - Mutasi/Harmonik: 2 2/3' (Hitam), 1 3/5' (Hitam), 1 1/3' (Hitam)
- **Dual Manual + Pedalboard Support:**
  - Upper Manual (MIDI Channel 1)
  - Lower Manual (MIDI Channel 2)
  - Pedalboard (16' & 8' bass drawbars - MIDI Channel 3)
  - Mode Split Keyboard otomatis jika pengguna hanya memakai satu keyboard MIDI 1-channel.
- **Foldback:** Nada-nada tinggi pada harmonik atas yang melampaui frekuensi tonewheel ke-91 secara otomatis melipat kembali ke satu oktaf di bawahnya.

### 4.3. Karakter Mekanis & Artikulasi

- **Key Click:** Generator filtered noise burst (durasi 2–5 ms) dengan variasi velocity/randomness mikro pada saat Note On dan Note Off untuk mensimulasikan percikan kontak logam ke busbar. Pengaturan level Key Click dapat diatur pengguna (0% – 100%).
- **Harmonic Percussion:**
  - Saklar On/Off
  - Volume: Normal / Soft
  - Decay: Fast (~150 ms) / Slow (~400 ms)
  - Harmonic Select: 2nd (4') / 3rd (2 2/3')
  - Perilaku Single-Trigger (hanya berbunyi ketika seluruh tuts sebelumnya dilepas) dan memotong volume drawbar 1' saat aktif (sesuai sirkuit asli B-3).

### 4.4. Scanner Vibrato & Chorus

- Selector 6 posisi: V1, V2, V3 (Vibrato) dan C1, C2, C3 (Chorus).
- Saklar aktivasi independen untuk Upper Manual dan Lower Manual.
- Implementasi menggunakan modulated delay-line (~6.8 Hz LFO) yang dicampur dengan sinyal dry untuk mode Chorus.

### 4.5. Preamp Overdrive & Rotary Speaker (Leslie 122 Sim)

- **Tube Preamp Drive:** Saturasi tabung asimetris (soft-clipping) dengan kontrol Drive untuk menghasilkan geraman (growl) khas rock/blues.
- **Dual-Rotor Simulation:**
  - Crossover Filter pada 800 Hz (memisahkan Bass Rotor/Drum dan Treble Horn).
  - Kontrol Kecepatan: Chorale (Slow), Stop (Brake), dan Tremolo (Fast).
  - Physics Inertia: Akselerasi dan deselerasi bertahap saat perpindahan kecepatan (Horn lebih cepat mencapai target RPM dibanding Drum).
  - Efek gabungan: Amplitude Modulation, Doppler Pitch Modulation, dan Dynamic Low-Pass Filtering berdasarkan sudut rotasi relatif terhadap mikrofon virtual.
  - Kontrol jarak mikrofon (Mic Distance) dan lebar stereo (Stereo Spread).

## 5. Antarmuka Pengguna (UI/UX Requirements)

- **Layout & Estetika:** Skeuomorphic modern bergaya panel kayu walnut dan kontrol klasik Hammond dengan skala UI yang dapat diubah (resizable vector/high-DPI GUI dari 75% hingga 200%).
- **Tampilan Utama:**
  - Tab/Area kontrol Upper Drawbars, Lower Drawbars, dan Pedal Drawbars.
  - Panel Rocker Switches untuk Vibrato/Chorus dan Percussion.
  - Panel Rotary & Amp (Drive, Leslie Speed Switch dengan indikator visual putaran rotor, Reverb).
- **MIDI Learn & Preset Manager:**
  - Klik kanan pada drawbar atau saklar mana pun untuk MIDI Learn.
  - Preset Browser dengan kategori bawaan (Jazz, Gospel, Rock, Ballad, Percussive, Pad).

## 6. Persyaratan Teknis & Non-Fungsional (Technical & Non-Functional)

- **Format Plugin:** VST3, Audio Unit (AU), Standalone Executable.
- **Sample Rate Support:** 44.1 kHz, 48 kHz, 88.2 kHz, 96 kHz, 192 kHz (DSP coefficient menyesuaikan sample rate secara dinamis).
- **Thread Safety:** Pemisahan ketat antara Audio Thread (real-time DSP, bebas memory allocation / mutex lock) dan UI Thread.
- **State Serialization:** Seluruh posisi drawbar, saklar, dan konfigurasi MIDI tersimpan otomatis dalam proyek DAW (Daw State Save/Recall).

## 7. Milestone Pengembangan (Development Roadmap)

| Fase | Target Deliverable | Fokus Pekerjaan |
| --- | --- | --- |
| **Fase 1: Prototype DSP** | Audio Engine Dasar | Setup JUCE project, implementasi 91 free-running sine oscillators, 9 drawbars, dan foldback. |
| **Fase 2: Karakter B-3** | Mekanika & Artikulasi | Implementasi Key Click, Harmonic Percussion, dan Scanner Vibrato/Chorus. |
| **Fase 3: Efek & Kabinet** | Leslie & Preamp | Implementasi Tube Overdrive, 800Hz Crossover, dan Dual-Rotor Leslie Simulator. |
| **Fase 4: GUI & Kontrol** | Antarmuka & MIDI | Pembuatan komponen grafis drawbar, rocker switch, sistem MIDI Learn, dan Preset Manager. |
| **Fase 5: QA & Release** | Pengujian & Build | Uji beban CPU, uji kompatibilitas di DAW utama (Ableton, Cubase, FL Studio, Logic, Reaper), build installer. |

## 8. Kriteria Keberhasilan (Acceptance Criteria)

- Tidak ada audio glitch, pop, atau click yang tidak diinginkan saat mengubah posisi drawbar atau berpindah preset saat nada sedang dimainkan.
- Seluruh 9 drawbar dan saklar Leslie dapat dikendalikan melalui MIDI CC eksternal dengan respons mulus (parameter smoothing).
- Plugin lolos validasi pluginval (standar pengujian stabilitas VST3/AU) tanpa error atau memory leak.
