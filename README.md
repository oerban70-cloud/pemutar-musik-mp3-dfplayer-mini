# Pemutar Musik MP3 — ESP32 + DFPlayer Mini + Tombol + LCD I2C

Pemutar musik mandiri yang lagunya tersimpan di kartu microSD, jadi tetap
bisa bunyi tanpa HP dan tanpa sinyal. Modul DFPlayer Mini membaca file MP3
dari kartu SD dan menggerakkan speaker sendiri; ESP32 hanya mengirim
perintah lewat UART: main/jeda, lagu berikut/sebelumnya, dan naik-turun
volume. Lima tombol fisik mengatur semuanya, dan layar LCD 16x2
menampilkan nomor lagu, status putar/jeda, dan volume.

Video penjelasan (60 detik): https://youtube.com/shorts/hKvbxUYnxZk

## Cara kerja

1. **Isi kartu microSD** — salin file MP3 dengan nama `0001.mp3`,
   `0002.mp3`, dan seterusnya (maksimal 9999 lagu) ke kartu microSD,
   lalu pasang kartunya di slot DFPlayer Mini.
2. **Tekan PLAY** — lagu pertama langsung diputar. Tekan sekali lagi
   untuk jeda, tekan lagi untuk lanjut (`play()` / `pause()` /
   `start()` di library DFPlayer).
3. **Pindah lagu** — tombol NEXT menambah nomor lagu, PREV menguranginya.
   Di lagu terakhir tombol NEXT tidak berbuat apa-apa, begitu juga PREV
   di lagu pertama, jadi tidak pernah melompat tiba-tiba ke lagu 1.
4. **Volume** — tombol VOL+ dan VOL- mengubah volume 2 tingkat sekali
   tekan, dari 0 sampai 30 (awal 20). Mentok atas atau bawah berarti
   volume tidak berubah lagi.
5. **Layar LCD** — baris pertama menampilkan nomor lagu ("Lagu 03/12"),
   baris kedua status ("PUTAR" atau "JEDA") dan volume ("Vol:20").
   Kalau kartu SD kosong, LCD menampilkan "Tidak ada lagu" dan meminta
   pengguna mengisi kartu dulu.
6. **Tombol anti-pantulan** — tiap tombol dibaca dengan debounce 20 ms
   tanpa `delay()`, jadi satu kali tekan dihitung tepat satu kali dan
   loop utama tetap bebas memproses perintah lain.
7. **Kalau DFPlayer tidak terdeteksi** — LCD menampilkan "DFPlayer gagal"
   dan program mencoba menyambung lagi tiap 2 detik, jadi kabel RX/TX
   yang longgar langsung ketahuan tanpa harus menebak-nebak.

## Wiring

| DFPlayer Mini | ESP32 / lain |
|---------------|--------------|
| RX | GPIO17 (TX2 ESP32) |
| TX | GPIO16 (RX2 ESP32) |
| VCC | 5V |
| GND | GND |
| SPK1 / SPK2 | Speaker 3W 4 ohm (langsung, tanpa amplifier tambahan) |

| Tombol (INPUT_PULLUP, tekan = ke GND) | ESP32 |
|----------------------------------------|-------|
| PLAY/PAUSE (main / jeda) | GPIO32 |
| NEXT (lagu berikutnya) | GPIO33 |
| PREV (lagu sebelumnya) | GPIO25 |
| VOL+ | GPIO26 |
| VOL- | GPIO27 |

| LCD 16x2 I2C (alamat 0x27) | ESP32 |
|-----------------------------|-------|
| VCC | 5V |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

| Daya | ESP32 |
|------|-------|
| Adaptor USB 5V 2A | VIN ESP32 |

Perhatian: RX dan TX **disilang** — TX modul ke RX ESP32, RX modul ke
TX ESP32. Kalau dibalik, DFPlayer tidak menjawab perintah sama sekali.
Skema lengkap: `schematic.png`.

## Konfigurasi

Semua angka yang bisa diubah ada di bagian atas sketch
(`PemutarMusikMp3DfplayerMini.ino`): pin UART dan tombol, alamat LCD,
volume awal (20), langkah volume (2), batas volume (0–30), dan waktu
debounce (20 ms). Ganti `VOLUME_AWAL` kalau mau alat langsung berbunyi
pelan atau keras saat dinyalakan.

## Library yang dibutuhkan

- DFRobotDFPlayerMini 1.0.6
- LiquidCrystal_I2C 1.1.2

Semua library disertakan sebagai ZIP di folder `libraries/` — ekstrak ke
folder `libraries` Arduino IDE.

## Angka compile (terverifikasi)

Di-compile dengan `arduino-cli` 1.6.0, ESP32 core 4.0.0,
`--fqbn esp32:esp32:esp32`, 30 November 2026:

- Sketch: **318.589 byte (24%)** dari program storage (maks. 1.310.720 byte)
- RAM: **24.712 byte (7%)** dari dynamic memory (maks. 327.680 byte)
- File sketch: 7.987 byte

Angka datasheet DFPlayer Mini (DFRobot): tegangan 3,3–5 V, UART 9600 baud,
mendukung kartu microSD sampai 32 GB (FAT16/FAT32), daya speaker 3 W
(4 ohm). LCD 16x2 I2C: alamat 0x27 atau 0x3F, backpack PCF8574.

## Lisensi

MIT — lihat `LICENSE`.
