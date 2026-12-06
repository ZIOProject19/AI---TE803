#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "edge_triase_model.h"  // Model Decision Tree hasil ekspor dari Colab

// --- Konfigurasi Pin & Perangkat ---
#define BUZZER_PIN 19    // GPIO 19 (D19) - sejajar satu sisi dengan D21 (SDA) dan D22 (SCL)
#define BOOT_BTN_PIN 0   // Tombol BOOT bawaan ESP32 untuk ganti mode demo
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Menggunakan driver SH1106G untuk modul OLED BF-S
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
MAX30105 particleSensor;

// --- Variabel Perhitungan Detak Jantung (BPM) & HRV ---
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute = 75.0;
int beatAvg = 75;
float prevBeatDelta = 800.0;
float hrvRmssd = 45.0;

// --- Variabel Sinyal Optik MAX30102 (SpO2, PI, AC/DC) ---
float spo2Value = 98.0;
float perfusionIndex = 3.5;
float irAcDc = 0.042;
float redAcDc = 0.020;

uint32_t irMin = 200000, irMax = 0, irSum = 0;
uint32_t redMin = 200000, redMax = 0, redSum = 0;
int sampleCount = 0;

// --- Variabel Mode Demo & Timer ---
// 0 = LIVE (Sensor Asli)
// 1 = DEMO Tingkat 1 (Mild-Arrhythmia)
// 2 = DEMO Tingkat 2 (Hypoxia-Warning)
// 3 = DEMO Tingkat 3 (Critical-Alert + Buzzer)
int demoMode = 0;
bool lastBtnState = HIGH;
unsigned long lastDisplayUpdate = 0;
bool invertScreen = false;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);  // Pastikan buzzer mati saat awal menyala
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);  // SDA = GPIO 21, SCL = GPIO 22
  delay(300);          // Jeda daya agar modul OLED siap menerima perintah

  // Inisialisasi OLED BF-S (coba 0x3C, otomatis pindah ke 0x3D jika perlu)
  if (!display.begin(0x3C, true)) {
    display.begin(0x3D, true);
  }

  // Bersihkan RAM layar dua kali agar tidak ada sisa static noise
  display.invertDisplay(false);
  display.clearDisplay();
  display.display();
  delay(50);

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 15);
  display.println("EDGE AI SMART HEALTH");
  display.setCursor(0, 32);
  display.println("Inisialisasi MAX30102");
  display.display();

  // Inisialisasi Sensor MAX30102
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 tidak ditemukan! Periksa kabel SDA/SCL/3V3/GND.");
    while (1);
  }

  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeIR(0x1F);

  // Turunkan clock I2C ke 100kHz agar komunikasi ke OLED stabil & bebas noise
  Wire.setClock(100000);

  Serial.println("Sistem Siap! Tekan tombol BOOT (GPIO 0) untuk siklus LIVE / DEM1 / DEM2 / DEM3.");
  delay(1000);
}

void loop() {
  // 1. Cek Tombol BOOT untuk Ganti Mode Presentasi (Siklus 4 Mode: 0 -> 1 -> 2 -> 3)
  bool btnState = digitalRead(BOOT_BTN_PIN);
  if (lastBtnState == HIGH && btnState == LOW) {
    delay(50);  // Debounce
    if (digitalRead(BOOT_BTN_PIN) == LOW) {
      demoMode = (demoMode + 1) % 4;
      Serial.print(">> Ganti Mode ke: ");
      if (demoMode == 0) Serial.println("LIVE SENSOR");
      else if (demoMode == 1) Serial.println("DEMO TINGKAT 1 (Mild-Arrhythmia)");
      else if (demoMode == 2) Serial.println("DEMO TINGKAT 2 (Hypoxia-Warning)");
      else Serial.println("DEMO TINGKAT 3 (Critical-Alert)");
    }
  }
  lastBtnState = btnState;

  // 2. Pembacaan Sensor MAX30102 Secara Kontinu
  long irValue = particleSensor.getIR();
  long redValue = particleSensor.getRed();
  bool fingerDetected = (irValue > 50000);

  if (fingerDetected) {
    // Deteksi Puncak Detak Jantung (Beat)
    if (checkForBeat(irValue) == true) {
      long delta = millis() - lastBeat;
      lastBeat = millis();

      float instantBpm = 60.0 / (delta / 1000.0);
      if (instantBpm < 220 && instantBpm > 30) {
        rates[rateSpot++] = (byte)instantBpm;
        rateSpot %= RATE_SIZE;

        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++) beatAvg += rates[x];
        beatAvg /= RATE_SIZE;
        beatsPerMinute = (float)beatAvg;

        // Estimasi HRV RMSSD sederhana dari selisih antar-beat
        float diff = abs((float)delta - prevBeatDelta);
        hrvRmssd = constrain((hrvRmssd * 0.7) + (diff * 0.3), 8.0, 90.0);
        prevBeatDelta = (float)delta;
      }
    }

    // Kumpulkan 50 sampel optik untuk hitung rasio AC/DC, Perfusion Index, & SpO2
    if (irValue < irMin) irMin = irValue;
    if (irValue > irMax) irMax = irValue;
    irSum += irValue;

    if (redValue < redMin) redMin = redValue;
    if (redValue > redMax) redMax = redValue;
    redSum += redValue;
    sampleCount++;

    if (sampleCount >= 50) {
      float irDC = (float)irSum / sampleCount;
      float redDC = (float)redSum / sampleCount;
      float irAC = (float)(irMax - irMin);
      float redAC = (float)(redMax - redMin);

      if (irDC > 0 && redDC > 0 && irAC > 0) {
        irAcDc = constrain(irAC / irDC, 0.002, 0.15);
        redAcDc = constrain(redAC / redDC, 0.002, 0.20);
        perfusionIndex = constrain(irAcDc * 100.0, 0.2, 10.0);

        float R = redAcDc / irAcDc;
        float calcSpo2 = 110.0 - (25.0 * R);
        spo2Value = constrain(calcSpo2, 85.0, 99.8);
      }

      // Reset buffer sampel optik
      irMin = 200000; irMax = 0; irSum = 0;
      redMin = 200000; redMax = 0; redSum = 0;
      sampleCount = 0;
    }
  }

  // 3. Eksekusi Inferensi AI & Update OLED setiap 500 ms
  if (millis() - lastDisplayUpdate >= 500) {
    lastDisplayUpdate = millis();

    float inBPM = beatsPerMinute;
    float inSpO2 = spo2Value;
    float inHRV = hrvRmssd;
    float inPI = perfusionIndex;
    float inIR = irAcDc;
    float inRed = redAcDc;

    // Jika Mode Demo Aktif, injeksikan parameter uji ke otak Decision Tree
    if (demoMode == 1) {
      // Simulasi Tingkat 1: Mild-Arrhythmia (Takikardia ringan, SpO2 aman)
      inBPM = 115.0;
      inSpO2 = 96.5;
      inHRV = 25.0;
      inPI = 2.6;
      inIR = 0.031;
      inRed = 0.017;
    } else if (demoMode == 2) {
      // Simulasi Tingkat 2: Hypoxia-Warning (SpO2 turun ke 91.5%, BPM normal)
      inBPM = 88.0;
      inSpO2 = 91.5;
      inHRV = 32.0;
      inPI = 2.1;
      inIR = 0.024;
      inRed = 0.018;
    } else if (demoMode == 3) {
      // Simulasi Tingkat 3: Critical-Alert (Hipoksia berat + Takikardia ekstrem)
      inBPM = 148.0;
      inSpO2 = 86.0;
      inHRV = 12.0;
      inPI = 1.0;
      inIR = 0.012;
      inRed = 0.011;
    }

    // --- PROSES EDGE AI INFERENCE + UKUR LATENSI MIKRODETIK ---
    unsigned long tStart = micros();
    int kelasTriase = predict_triase(inBPM, inSpO2, inHRV, inPI, inIR, inRed);
    unsigned long latensiUs = micros() - tStart;
    const char* statusTeks = label_triase(kelasTriase);

    // --- KONTROL ACTIVE BUZZER 2-PIN (Menyala HANYA saat Tingkat 3 / Critical-Alert) ---
    bool buzzerAktif = false;
    if (demoMode == 0 && !fingerDetected) {
      kelasTriase = -1;
      digitalWrite(BUZZER_PIN, LOW);
    } else if (kelasTriase == 3) {
      buzzerAktif = true;
      digitalWrite(BUZZER_PIN, !digitalRead(BUZZER_PIN));  // Bunyi bip-bip putus-putus
    } else {
      digitalWrite(BUZZER_PIN, LOW);
    }

    // --- TAMPILAN SERIAL MONITOR ---
    Serial.print("[");
    if (demoMode == 0) Serial.print("LIVE");
    else if (demoMode == 1) Serial.print("DEMO-1");
    else if (demoMode == 2) Serial.print("DEMO-2");
    else Serial.print("DEMO-3");
    Serial.print("] ");

    if (kelasTriase == -1) {
      Serial.println("Tempelkan jari pada sensor MAX30102...");
    } else {
      Serial.printf("BPM: %.1f | SpO2: %.1f%% | Tingkat: %d (%s) | Latensi: %lu us | Buzzer: %s\n",
                    inBPM, inSpO2, kelasTriase, statusTeks, latensiUs, buzzerAktif ? "ON!" : "OFF");
    }

    // --- TAMPILAN LAYAR OLED 128x64 ---
    display.clearDisplay();
    if (kelasTriase == 3) {
      invertScreen = !invertScreen;
      display.invertDisplay(invertScreen);
    } else {
      display.invertDisplay(false);
    }

    // Baris 1: Header & Mode
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(0, 0);
    display.print("EDGE AI TRIASE ");
    if (demoMode == 0) display.print("[LIVE]");
    else if (demoMode == 1) display.print("[DEM1]");
    else if (demoMode == 2) display.print("[DEM2]");
    else display.print("[DEM3]");
    display.drawLine(0, 10, 128, 10, SH110X_WHITE);

    if (kelasTriase == -1) {
      display.setCursor(10, 26);
      display.println("Tempelkan Jari ke");
      display.setCursor(22, 38);
      display.println("Sensor MAX30102");
    } else {
      // Baris 2: BPM dan SpO2
      display.setCursor(0, 15);
      display.printf("BPM : %.1f", inBPM);
      display.setCursor(68, 15);
      display.printf("SpO2: %.1f%%", inSpO2);

      // Baris 3: Tingkat Triase
      display.drawLine(0, 27, 128, 27, SH110X_WHITE);
      display.setCursor(0, 32);
      display.printf("TINGKAT %d:", kelasTriase);
      display.setCursor(0, 43);
      display.println(statusTeks);

      // Baris 4: Latensi Inferensi & Status Buzzer
      display.drawLine(0, 53, 128, 53, SH110X_WHITE);
      display.setCursor(0, 56);
      display.printf("Inf:%lu us  Buz:%s", latensiUs, buzzerAktif ? "ON!" : "OFF");
    }
    display.display();
  }
}