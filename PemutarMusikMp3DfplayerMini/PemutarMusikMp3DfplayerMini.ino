// Pemutar Musik MP3 — ESP32 + DFPlayer Mini + 5 Tombol + LCD I2C 16x2
//
// Kartu microSD berisi file MP3 dibaca modul DFPlayer Mini, ESP32 hanya
// mengirim perintah lewat UART (Serial2): main/jeda, lagu berikut /
// sebelumnya, dan naik-turun volume. Judul tidak bisa dibaca dari kartu
// SD oleh DFPlayer, jadi LCD menampilkan nomor trek + status + volume.
//
// Tombol (INPUT_PULLUP, tekan = LOW, debounce 20 ms):
//   PLAY/PAUSE  GPIO32 — tekan sekali jeda, tekan lagi lanjut
//   NEXT        GPIO33 — lagu berikutnya (mentok di lagu terakhir)
//   PREV        GPIO25 — lagu sebelumnya (mentok di lagu pertama)
//   VOL +       GPIO26 — volume naik 2 (maks. 30)
//   VOL -       GPIO27 — volume turun 2 (min. 0)
//
// DFPlayer Mini: RX modul <- TX2 ESP32 (GPIO17), TX modul -> RX2 ESP32
//   (GPIO16), baud 9600. VCC modul 5V, speaker 3W 4 ohm di SPK1/SPK2.
//   File MP3 di kartu microSD, nama 0001.mp3, 0002.mp3, dst.
// LCD I2C 16x2 alamat 0x27: SDA GPIO21, SCL GPIO22, VCC 5V.
// Daya: adaptor USB 5V 2A -> VIN ESP32.
//
// Library: DFRobotDFPlayerMini 1.0.6, LiquidCrystal_I2C 1.1.2.
// Di-compile dengan arduino-cli 1.6.0, ESP32 core 4.0.0,
// --fqbn esp32:esp32:esp32 (lihat README.md untuk angka pastinya).

#include <DFRobotDFPlayerMini.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// ---------- Konfigurasi pin ----------
const uint8_t PIN_DFPLAYER_RX = 16;  // RX2 ESP32 <- TX DFPlayer
const uint8_t PIN_DFPLAYER_TX = 17;  // TX2 ESP32 -> RX DFPlayer
const uint8_t PIN_TOMBOL_PLAY = 32;  // main / jeda
const uint8_t PIN_TOMBOL_NEXT = 33;  // lagu berikutnya
const uint8_t PIN_TOMBOL_PREV = 25;  // lagu sebelumnya
const uint8_t PIN_TOMBOL_VOL_NAIK = 26;  // volume naik
const uint8_t PIN_TOMBOL_VOL_TURUN = 27;  // volume turun
const uint8_t PIN_I2C_SDA = 21;
const uint8_t PIN_I2C_SCL = 22;

// ---------- Konfigurasi DFPlayer & LCD ----------
const uint32_t BAUD_DFPLAYER = 9600;
const uint8_t ALAMAT_LCD = 0x27;
const uint8_t LEBAR_LCD = 16;
const uint8_t TINGGI_LCD = 2;

// ---------- Konfigurasi perilaku ----------
const uint8_t VOLUME_AWAL = 20;      // DFPlayer: 0-30
const uint8_t VOLUME_MAKS = 30;
const uint8_t VOLUME_MIN = 0;
const uint8_t LANGKAH_VOLUME = 2;
const uint16_t LAGU_PERTAMA = 1;
const unsigned long WAKTU_DEBOUNCE_MS = 20;  // saring pantulan tombol
const unsigned long JEDA_ULANG_DFPLAYER_MS = 2000;  // coba lagi bila gagal

DFRobotDFPlayerMini pemutar;
LiquidCrystal_I2C layar(ALAMAT_LCD, LEBAR_LCD, TINGGI_LCD);

uint16_t nomorLagu = LAGU_PERTAMA;
int jumlahLagu = 0;
uint8_t volumeSaatIni = VOLUME_AWAL;
bool sedangPutar = false;
bool pemutarSiap = false;

// Status tiap tombol untuk debounce (tanpa delay, tanpa interupsi).
struct StatusTombol {
  uint8_t pin;
  bool keadaanTerakhir;       // HIGH = belum ditekan
  bool keadaanStabil;         // keadaan setelah debounce
  unsigned long waktuPerubahanTerakhir;
};

StatusTombol tombol[] = {
  {PIN_TOMBOL_PLAY, HIGH, HIGH, 0},
  {PIN_TOMBOL_NEXT, HIGH, HIGH, 0},
  {PIN_TOMBOL_PREV, HIGH, HIGH, 0},
  {PIN_TOMBOL_VOL_NAIK, HIGH, HIGH, 0},
  {PIN_TOMBOL_VOL_TURUN, HIGH, HIGH, 0},
};
const uint8_t JUMLAH_TOMBOL = sizeof(tombol) / sizeof(tombol[0]);

void setup() {
  Serial.begin(115200);
  setupLayar();
  setupTombol();
  setupPemutar();
}

void loop() {
  if (!pemutarSiap) {
    // DFPlayer belum terdeteksi: coba lagi tiap 2 detik, LCD tetap
    // menampilkan pesan kesalahan supaya pengguna tahu penyebabnya.
    static unsigned long waktuCobaTerakhir = 0;
    if (millis() - waktuCobaTerakhir >= JEDA_ULANG_DFPLAYER_MS) {
      waktuCobaTerakhir = millis();
      setupPemutar();
    }
    return;
  }
  bacaTombol();
}

// ---------- Setup ----------

void setupLayar() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  layar.init();
  layar.backlight();
  layar.clear();
  layar.setCursor(0, 0);
  layar.print("MP3 Player");
  layar.setCursor(0, 1);
  layar.print("DFPlayer Mini");
}

void setupTombol() {
  for (uint8_t i = 0; i < JUMLAH_TOMBOL; i++) {
    pinMode(tombol[i].pin, INPUT_PULLUP);
  }
}

void setupPemutar() {
  Serial2.begin(BAUD_DFPLAYER, SERIAL_8N1, PIN_DFPLAYER_RX, PIN_DFPLAYER_TX);
  if (!pemutar.begin(Serial2)) {
    Serial.println("DFPlayer tidak terdeteksi, periksa kabel RX/TX dan kartu SD.");
    layar.clear();
    layar.setCursor(0, 0);
    layar.print("DFPlayer gagal");
    layar.setCursor(0, 1);
    layar.print("Cek kabel + SD");
    pemutarSiap = false;
    return;
  }
  pemutarSiap = true;
  jumlahLagu = pemutar.readFileCounts();
  if (jumlahLagu <= 0) {
    jumlahLagu = 0;
    Serial.println("Kartu SD kosong atau tidak ada file MP3.");
  }
  volumeSaatIni = VOLUME_AWAL;
  pemutar.volume(volumeSaatIni);
  nomorLagu = LAGU_PERTAMA;
  if (jumlahLagu > 0) {
    pemutar.play(nomorLagu);
    sedangPutar = true;
  }
  tampilkanLayar();
  Serial.print("DFPlayer siap, jumlah lagu: ");
  Serial.println(jumlahLagu);
}

// ---------- Tombol (debounce tanpa delay) ----------

// Baca semua tombol; tiap transisi HIGH -> LOW yang stabil diartikan
// sebagai satu kali tekan, lalu aksi yang sesuai langsung dijalankan.
void bacaTombol() {
  for (uint8_t i = 0; i < JUMLAH_TOMBOL; i++) {
    bool keadaan = digitalRead(tombol[i].pin);
    if (keadaan != tombol[i].keadaanTerakhir) {
      tombol[i].waktuPerubahanTerakhir = millis();
    }
    if (millis() - tombol[i].waktuPerubahanTerakhir >= WAKTU_DEBOUNCE_MS) {
      if (keadaan != tombol[i].keadaanStabil) {
        tombol[i].keadaanStabil = keadaan;
        if (keadaan == LOW) {
          tanganiTekan(tombol[i].pin);
        }
      }
    }
    tombol[i].keadaanTerakhir = keadaan;
  }
}

void tanganiTekan(uint8_t pin) {
  if (pin == PIN_TOMBOL_PLAY) {
    jedaAtauLanjut();
  } else if (pin == PIN_TOMBOL_NEXT) {
    laguBerikutnya();
  } else if (pin == PIN_TOMBOL_PREV) {
    laguSebelumnya();
  } else if (pin == PIN_TOMBOL_VOL_NAIK) {
    ubahVolume(true);
  } else if (pin == PIN_TOMBOL_VOL_TURUN) {
    ubahVolume(false);
  }
}

// ---------- Aksi pemutar ----------

void jedaAtauLanjut() {
  if (jumlahLagu == 0) {
    return;
  }
  if (sedangPutar) {
    pemutar.pause();
    sedangPutar = false;
    Serial.println("Jeda");
  } else {
    pemutar.start();
    sedangPutar = true;
    Serial.println("Lanjut");
  }
  tampilkanLayar();
}

void laguBerikutnya() {
  if (jumlahLagu == 0 || nomorLagu >= jumlahLagu) {
    return;  // sudah di lagu terakhir, jangan melompat ke lagu 1
  }
  nomorLagu++;
  pemutar.play(nomorLagu);
  sedangPutar = true;
  Serial.print("Lagu berikutnya: ");
  Serial.println(nomorLagu);
  tampilkanLayar();
}

void laguSebelumnya() {
  if (jumlahLagu == 0 || nomorLagu <= LAGU_PERTAMA) {
    return;  // sudah di lagu pertama
  }
  nomorLagu--;
  pemutar.play(nomorLagu);
  sedangPutar = true;
  Serial.print("Lagu sebelumnya: ");
  Serial.println(nomorLagu);
  tampilkanLayar();
}

void ubahVolume(bool naik) {
  if (naik && volumeSaatIni + LANGKAH_VOLUME <= VOLUME_MAKS) {
    volumeSaatIni += LANGKAH_VOLUME;
  } else if (!naik && volumeSaatIni >= VOLUME_MIN + LANGKAH_VOLUME) {
    volumeSaatIni -= LANGKAH_VOLUME;
  } else {
    return;  // sudah mentok, volume tidak berubah
  }
  pemutar.volume(volumeSaatIni);
  Serial.print("Volume: ");
  Serial.println(volumeSaatIni);
  tampilkanLayar();
}

// ---------- Layar ----------

// Baris 1: nomor lagu ("Lagu 03/12"), baris 2: status + volume
// ("PUTAR Vol:20" atau "JEDA  Vol:20"). Bila kartu SD kosong,
// tampilkan pesan supaya pengguna tahu harus mengisi lagu dulu.
void tampilkanLayar() {
  layar.clear();
  if (jumlahLagu == 0) {
    layar.setCursor(0, 0);
    layar.print("Tidak ada lagu");
    layar.setCursor(0, 1);
    layar.print("Isi kartu SD");
    return;
  }
  layar.setCursor(0, 0);
  layar.print("Lagu ");
  if (nomorLagu < 10) {
    layar.print("0");
  }
  layar.print(nomorLagu);
  layar.print("/");
  layar.print(jumlahLagu);
  layar.setCursor(0, 1);
  layar.print(sedangPutar ? "PUTAR" : "JEDA ");
  layar.print(" Vol:");
  layar.print(volumeSaatIni);
}
