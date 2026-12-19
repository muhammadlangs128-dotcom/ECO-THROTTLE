#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ===================== KONSTANTA =====================
// --- Pin ---
const int PIN_THROTTLE = 34;
const int PIN_BUZZER   = 25;
const int PIN_SDA      = 21;
const int PIN_SCL      = 22;

// --- OLED ---
const int OLED_LEBAR   = 128;
const int OLED_TINGGI  = 64;
const int OLED_ALAMAT  = 0x3C;

// --- ADC ---
const int ADC_MAKS     = 4095;

// --- Throttle ---
const int   JUMLAH_SAMPEL  = 10;
const float DEADZONE_BAWAH = 2.0;
const float DEADZONE_ATAS  = 98.0;

// --- Arus ---
const float ARUS_PUNCAK    = 30.0;  // arus pada throttle 100% (A)
const float FAKTOR_LAG     = 0.05;  // 0..1, makin kecil makin lambat naik/turun
const float BATAS_ALARM_ON  = 25.0; // alarm aktif jika arus > 25 A
const float BATAS_ALARM_OFF = 22.0; // alarm mati jika arus < 22 A

// --- Buzzer ---
const int BUZZER_FREKUENSI = 2000;  // Hz
const unsigned long BUZZER_INTERVAL = 200; // bunyi 200 ms, diam 200 ms

// --- Banner berkedip di OLED ---
const unsigned long BANNER_INTERVAL = 300;

// --- Waktu (ms) ---
const unsigned long INTERVAL_BACA_THROTTLE = 10;
const unsigned long INTERVAL_HITUNG_ARUS   = 20;
const unsigned long INTERVAL_LAYAR         = 50;
const unsigned long INTERVAL_SERIAL        = 200;

// ===================== OBJEK & VARIABEL =====================
Adafruit_SSD1306 layar(OLED_LEBAR, OLED_TINGGI, &Wire, -1);

int   bufferSampel[JUMLAH_SAMPEL];
int   indeksSampel   = 0;
long  totalSampel    = 0;
float throttlePersen = 0.0;
float arusBaterai    = 0.0;
bool  overCurrent    = false;

bool bunyiAktif   = false;  // status buzzer saat ini (nada/diam)
bool bannerTampil = true;   // status kedip banner

unsigned long tBaca = 0, tArus = 0, tLayar = 0, tSerial = 0;
unsigned long tBuzzer = 0, tBanner = 0;

// ===================== FUNGSI =====================

// Baca potensiometer, rata-ratakan, ubah ke persen, terapkan deadzone
void bacaThrottle() {
  totalSampel -= bufferSampel[indeksSampel];
  bufferSampel[indeksSampel] = analogRead(PIN_THROTTLE);
  totalSampel += bufferSampel[indeksSampel];
  indeksSampel = (indeksSampel + 1) % JUMLAH_SAMPEL;

  float rataRata = (float)totalSampel / JUMLAH_SAMPEL;
  float persen = rataRata * 100.0 / ADC_MAKS;

  if (persen < DEADZONE_BAWAH)     persen = 0.0;
  else if (persen > DEADZONE_ATAS) persen = 100.0;

  throttlePersen = persen;
}

// Arus target sebanding throttle, arus asli mengejar target secara bertahap
void hitungArus() {
  float target = throttlePersen / 100.0 * ARUS_PUNCAK;
  arusBaterai += (target - arusBaterai) * FAKTOR_LAG;  // efek lag (inersia)
  if (arusBaterai < 0.05) arusBaterai = 0.0;           // hindari sisa 0.0xx
}

// Histeresis: ON di atas 25 A, OFF hanya di bawah 22 A.
// Di antara 22 dan 25 A, status TIDAK berubah (tetap seperti sebelumnya).
void cekOverCurrent() {
  if (!overCurrent && arusBaterai > BATAS_ALARM_ON) {
    overCurrent = true;
  } else if (overCurrent && arusBaterai < BATAS_ALARM_OFF) {
    overCurrent = false;
  }
}

// Buzzer putus-putus tanpa delay(), hanya saat over current
void aturBuzzer(unsigned long sekarang) {
  if (!overCurrent) {
    noTone(PIN_BUZZER);
    bunyiAktif = false;
    return;
  }
  if (sekarang - tBuzzer >= BUZZER_INTERVAL) {
    tBuzzer = sekarang;
    bunyiAktif = !bunyiAktif;
    if (bunyiAktif) tone(PIN_BUZZER, BUZZER_FREKUENSI);
    else            noTone(PIN_BUZZER);
  }
}

// Gambar semua informasi ke OLED
void gambarLayar(unsigned long sekarang) {
  layar.clearDisplay();
  layar.setTextColor(SSD1306_WHITE);

  // 1. Persentase throttle (angka besar)
  layar.setTextSize(3);
  layar.setCursor(0, 0);
  layar.print((int)(throttlePersen + 0.5));
  layar.print("%");

  // 2. Arus baterai, 1 angka desimal
  layar.setTextSize(1);
  layar.setCursor(78, 0);
  layar.print("ARUS");
  layar.setCursor(78, 12);
  layar.print(arusBaterai, 1);
  layar.print(" A");

  // 3. Bar visual throttle
  const int BAR_X = 0, BAR_Y = 28, BAR_W = 128, BAR_H = 10;
  layar.drawRect(BAR_X, BAR_Y, BAR_W, BAR_H, SSD1306_WHITE);
  int isi = (int)(throttlePersen / 100.0 * (BAR_W - 4));
  layar.fillRect(BAR_X + 2, BAR_Y + 2, isi, BAR_H - 4, SSD1306_WHITE);

  // 4. Banner OVER CURRENT berkedip
  if (overCurrent) {
    if (sekarang - tBanner >= BANNER_INTERVAL) {
      tBanner = sekarang;
      bannerTampil = !bannerTampil;
    }
    if (bannerTampil) {
      layar.fillRect(0, 44, 128, 20, SSD1306_WHITE);
      layar.setTextColor(SSD1306_BLACK);  // teks hitam di atas blok putih
      layar.setTextSize(2);
      layar.setCursor(4, 47);
      layar.print("OVERCURRENT");
    }
  } else {
    bannerTampil = true;
  }

  layar.display();
}

// Format CSV untuk bonus: waktu, throttle, arus, status
void cetakSerial(unsigned long sekarang) {
  Serial.print(sekarang);          Serial.print(",");
  Serial.print(throttlePersen, 1); Serial.print(",");
  Serial.print(arusBaterai, 1);    Serial.print(",");
  Serial.println(overCurrent ? "OVER" : "OK");
}

// ===================== SETUP & LOOP =====================
void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  layar.begin(SSD1306_SWITCHCAPVCC, OLED_ALAMAT);
  layar.clearDisplay();
  layar.display();

  for (int i = 0; i < JUMLAH_SAMPEL; i++) bufferSampel[i] = 0;
  Serial.println("waktu_ms,throttle_persen,arus_A,status");
}

void loop() {
  unsigned long sekarang = millis();

  if (sekarang - tBaca >= INTERVAL_BACA_THROTTLE) {
    tBaca = sekarang;
    bacaThrottle();
  }
  if (sekarang - tArus >= INTERVAL_HITUNG_ARUS) {
    tArus = sekarang;
    hitungArus();
    cekOverCurrent();
  }
  aturBuzzer(sekarang);
  if (sekarang - tLayar >= INTERVAL_LAYAR) {
    tLayar = sekarang;
    gambarLayar(sekarang);
  }
  if (sekarang - tSerial >= INTERVAL_SERIAL) {
    tSerial = sekarang;
    cetakSerial(sekarang);
  }
}