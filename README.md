# Edge AI Smart Health: Sistem Triase Kardiovaskular Real-Time pada ESP32

Mata Kuliah: Artificial Intelligence (AI)
Program Studi: S1 Teknik Elektro, Telkom University
Platform Perangkat Keras: ESP32 DevKit V1, Sensor Optik MAX30102, OLED 0.96" I2C, Active Buzzer (GPIO 19)

## Anggota Tim

| 1 | Steven Kurniawan Sitorus | 101022400194 |
| 2 | Fedya Jelila | 101022400041 |
| 3 | Syauqi Chaerul Faiq | 101022400027 |

Program Studi: S1 Teknik Elektro, Telkom University

## Latar Belakang dan Arsitektur Sistem

Sistem klasifikasi dan triase kesehatan kardiovaskular portabel (Smart Health) ini bekerja secara offline dengan konsep On-Device Edge AI (TinyML). Pada arsitektur lama berbasis cloud, pembacaan sensor harus dikirim ke server eksternal sehingga memicu latensi jaringan dan risiko kegagalan analisis saat internet terputus. Dengan memindahkan model kecerdasan buatan langsung ke mikrokontroler ESP32 DevKit V1, sistem mampu memproses tanda vital Detak Jantung (BPM) dan Saturasi Oksigen (SpO2) secara instan di perangkat.

[Sensor MAX30102] -> [Filter Sinyal & Ekstraksi BPM/SpO2] -> [Inferensi C++ di ESP32] -> [OLED Display & Alarm Buzzer]

### Tahapan Kerja Sistem

- Tahap Pelatihan (Google Colab): Dataset klinis (BPM dan SpO2), benchmark 6 algoritma ML, seleksi model terbaik (Decision Tree), lalu ekstraksi aturan pohon keputusan ke kode C++ (`edge_triase_model.h`).
- Tahap Eksekusi (ESP32): MAX30102 membaca BPM dan SpO2 lewat I2C, ESP32 memfilter sinyal PPG, Decision Tree menentukan kelas triase (latensi sekitar 9 sampai 10 µs), dan hasilnya ditampilkan di OLED serta dibunyikan lewat buzzer (GPIO 19).

### Perbandingan Arsitektur Lama vs Edge AI

Pada arsitektur lama (Cloud AI), proses pengolahan data dilakukan melalui server eksternal menggunakan FastAPI dan LLM API. Sistem ini membutuhkan koneksi Wi-Fi dan internet untuk menjalankan proses prediksi. Waktu inferensinya berkisar dari ratusan milidetik hingga beberapa detik. Selain itu, data fisiologis pengguna harus dikirim ke server eksternal.

Pada arsitektur baru (Edge AI), seluruh proses pengolahan dan prediksi dilakukan langsung oleh mikrokontroler ESP32 menggunakan bahasa C++. Sistem dapat berjalan secara offline tanpa bergantung pada koneksi internet. Data fisiologis juga diproses secara lokal di dalam perangkat sehingga lebih terjaga privasinya. Berdasarkan target pengujian, latensi inferensi diperkirakan sekitar 9–10 µs. Angka ini perlu dibuktikan melalui pengukuran langsung pada perangkat ESP32.

## Struktur Repositori

1. 01_dataset

Berisi file dataset_triase_kardiovaskular_max30102.csv, yaitu dataset yang digunakan untuk melatih dan menguji model AI. Dataset berisi 2.000 sampel dengan 4 kelas berdasarkan BPM dan SpO2.

2. 02_colab_notebooks

Berisi file EdgeAI_SmartHealth.ipynb yang digunakan untuk menjalankan proses pelatihan dan membandingkan 6 algoritma Machine Learning, serta menghasilkan model Decision Tree dalam bentuk kode C++.

3. 03_esp32_firmware

Berisi program utama ESP32 dan model AI yang digunakan pada perangkat:
- edge_ai_triase.ino: Program utama ESP32 untuk membaca sensor MAX30102, menampilkan hasil pada OLED, dan mengaktifkan buzzer.
- edge_triase_model.h: File model Decision Tree dalam bentuk C++ yang digunakan ESP32 untuk melakukan prediksi secara langsung.
  
4. README.md

Berisi dokumentasi utama proyek, mulai dari penjelasan sistem, komponen yang digunakan, cara kerja alat, hingga informasi penggunaan program.


## Dataset dan Kriteria Klinis Triase

Dataset mengacu pada karakteristik sinyal Photoplethysmogram (PPG) klinis dari BIDMC PPG and Respiration Dataset (PhysioNet) yang diselaraskan dengan spesifikasi optik Datasheet MAX30102 (LED Red 660 nm dan IR 880 nm, rentang akurasi SpO2 efektif 70% sampai 100%).

- Jumlah Sampel: 2.000 pembacaan sensor (500 sampel seimbang per kelas)
- Fitur Input: `bpm` (heart rate dalam denyut/menit) dan `spo2` (saturasi oksigen darah dalam %)
- Target Output: 4 kelas triase

Sistem memiliki empat kelas klasifikasi berdasarkan hasil pembacaan BPM (detak jantung per menit) dan SpO2 (perkiraan kadar oksigen dalam darah).

1. Normal (Kode 0): Kondisi ini terdeteksi ketika BPM berada pada rentang 60–100 dan SpO2 minimal 95%. OLED menampilkan tulisan NORMAL, sedangkan buzzer dalam keadaan mati.

2. Mild-Arrhythmia (Kode 1): Kondisi ini terdeteksi ketika BPM berada pada rentang 44–59 atau 101–136, dengan SpO2 minimal 94%. OLED menampilkan tulisan MILD-ARRHYTHMIA, sedangkan buzzer berbunyi dengan jeda lambat.

3. Hypoxia-Warning (Kode 2): Kondisi ini terdeteksi ketika SpO2 berada pada rentang 88% hingga kurang dari 95%. OLED menampilkan tulisan HYPOXIA-WARNING, sedangkan buzzer berbunyi secara berkala.

4. Critical-Alert (Kode 3): Kondisi ini terdeteksi ketika SpO2 kurang dari 88%, BPM kurang dari 44, atau BPM lebih dari 136. OLED menampilkan tulisan CRITICAL-ALERT, sedangkan buzzer menyala terus-menerus.

Catatan: Kriteria tersebut merupakan aturan klasifikasi dalam proyek, bukan standar diagnosis medis. Hasil pembacaan MAX30102 dan klasifikasi sistem tidak dapat digunakan sebagai pengganti pemeriksaan tenaga medis.

## Perbandingan 6 Algoritma Machine Learning dan Kelayakan ESP32

Notebook `EdgeAI_SmartHealth.ipynb` mengevaluasi 6 algoritma menggunakan 10-Fold Stratified Cross Validation serta menghitung Skor Kelayakan Edge AI, dengan bobot 60% Macro F1-Score, 20% kecepatan inferensi, dan 20% efisiensi memori.

1. Decision Tree (model terpilih): Meraih skor kelayakan tertinggi karena aturan ambang batas klinis dapat diekstrak menjadi percabangan `if-else` C++ murni (`edge_triase_model.h`) tanpa menyimpan dataset latih di perangkat, dan dieksekusi dalam waktu sekitar 9 sampai 10 µs.
2. Random Forest: Menggabungkan ensemble pohon keputusan, tangguh meredam noise optik sensor MAX30102, dan cocok sebagai alternatif ensemble ringan dengan pembatasan jumlah pohon.
3. Support Vector Machine (kernel RBF): Presisi memisahkan batas non-linear dengan hyperplane, tetapi membutuhkan perhitungan fungsi eksponensial pada banyak support vector.
4. k-Nearest Neighbor (k-NN): Akurat, namun boros SRAM/Flash ESP32 karena harus menyimpan seluruh titik data latih untuk menghitung jarak.
5. Logistic Regression: Bobot linear sangat hemat memori, namun terbatas pada batas keputusan garis lurus tunggal.
6. Naïve Bayes (Gaussian): Sangat ringan, tetapi kurang optimal pada distribusi bimodal kelas Mild-Arrhythmia (bradikardia dan takikardia).

## Konfigurasi Perangkat Keras (Wiring ESP32)

Hubungkan MAX30102, OLED SSD1306 (0.96" I2C), dan Active Buzzer ke ESP32 DevKit V1:

| Komponen | Pin Modul | Pin ESP32 | Keterangan |
| MAX30102 | VIN | 3V3 | Catu daya 3.3V |
| MAX30102 | GND | GND | Ground bersama |
| MAX30102 | SDA | GPIO 21 | Data I2C |
| MAX30102 | SCL | GPIO 22 | Clock I2C |
| OLED 0.96" | VCC | 3V3 | Catu daya 3.3V |
| OLED 0.96" | GND | GND | Ground bersama |
| OLED 0.96" | SDA | GPIO 21 | Data I2C (alamat 0x3C) |
| OLED 0.96" | SCL | GPIO 22 | Clock I2C |
| Active Buzzer | + | GPIO 19 | Sinyal output alarm triase |
| Active Buzzer | - | GND | Ground bersama |

## Cara Menjalankan Proyek

### 1. Eksperimen di Google Colab

1. Buka `02_colab_notebooks/EdgeAI_SmartHealth.ipynb` di Google Colab.
2. Pilih menu Runtime, lalu Run All.
3. Amati hasil evaluasi enam algoritma (akurasi, presisi, recall, confusion matrix, dan skor kelayakan Edge AI).
4. Unduh file `edge_triase_model.h` yang otomatis dihasilkan di bagian akhir notebook.

### 2. Upload Firmware ke ESP32 (Arduino IDE)

1. Buka `03_esp32_firmware/edge_ai_triase/edge_ai_triase.ino` di Arduino IDE dan pastikan file `edge_triase_model.h` berada di folder yang sama.
2. Instal library melalui Library Manager:
   - SparkFun MAX3010x Pulse and Proximity Sensor Library
   - Adafruit SSD1306
   - Adafruit GFX Library
3. Pilih board DOIT ESP32 DEVKIT V1.
4. Hubungkan ESP32 ke komputer dengan kabel USB yang mendukung transfer data, pilih port COM yang sesuai, lalu klik Upload.
5. Buka Serial Monitor dengan baud rate 115200 dan tempelkan ujung jari pada sensor MAX30102 untuk mengamati pembacaan sensor serta status klasifikasi di OLED dan buzzer.

## Referensi Jurnal Ilmiah dan Datasheet

### A. Dataset Klinis, Sensor PPG MAX30102, dan TinyML

1. M. A. F. Pimentel et al., "Toward a Robust Estimation of Respiratory Rate From Pulse Oximeters," IEEE Transactions on Biomedical Engineering, vol. 64, no. 8, pp. 1914-1923, Aug. 2017. https://doi.org/10.1109/TBME.2016.2613124 | Dataset BIDMC PPG: https://physionet.org/content/bidmc/1.0.0/
2. A. L. Goldberger et al., "PhysioBank, PhysioToolkit, and PhysioNet: Components of a New Research Resource for Complex Physiologic Signals," Circulation, vol. 101, no. 23, pp. e215-e220, June 2000. https://doi.org/10.1161/01.CIR.101.23.e215
3. Maxim Integrated / Analog Devices, MAX30102 High-Sensitivity Pulse Oximeter and Heart-Rate Sensor for Wearable Health Datasheet, Rev. 1, 2018. https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30102.pdf
4. P. P. Ray, "A Review on TinyML: State-of-the-Art and Prospects," Journal of King Saud University - Computer and Information Sciences, vol. 34, no. 4, pp. 1595-1623, Apr. 2022. https://doi.org/10.1016/j.jksuci.2021.11.019
5. A. T. Prihatno, H. Nurcahyanto, and Y. M. Jang, "Predictive Maintenance and Real-Time Health Monitoring Using MAX30102 and ESP32," ICAIIC, IEEE, 2021. https://doi.org/10.1109/ICAIIC51459.2021.9415218
6. J. Moraes et al., "Advances in Photopletysmography Signal Analysis for Biomedical Applications," Sensors, vol. 18, no. 6, 1894, 2018. https://doi.org/10.3390/s18061894

### B. Jurnal Fondasi 6 Algoritma Machine Learning

7. J. R. Quinlan, "Induction of decision trees," Machine Learning, vol. 1, no. 1, pp. 81-106, Mar. 1986. https://doi.org/10.1007/BF00116251 (Decision Tree)
8. L. Breiman, "Random Forests," Machine Learning, vol. 45, no. 1, pp. 5-32, Oct. 2001. https://doi.org/10.1023/A:1010933404324 (Random Forest)
9. C. Cortes and V. Vapnik, "Support-vector networks," Machine Learning, vol. 20, no. 3, pp. 273-297, Sept. 1995. https://doi.org/10.1007/BF00994018 (Support Vector Machine)
10. T. Cover and P. Hart, "Nearest neighbor pattern classification," IEEE Transactions on Information Theory, vol. 13, no. 1, pp. 21-27, Jan. 1967. https://doi.org/10.1109/TIT.1967.1053964 (k-Nearest Neighbor)
11. D. W. Hosmer Jr., S. Lemeshow, and R. X. Sturdivant, Applied Logistic Regression, 3rd ed., John Wiley & Sons, 2013. https://doi.org/10.1002/9781118548387 (Logistic Regression)
12. H. Zhang, "The Optimality of Naive Bayes," Proceedings of the Seventeenth International FLAIRS Conference, pp. 562-567, 2004. https://cdn.aaai.org/FLAIRS/2004/Flairs04-097.pdf (Naïve Bayes)
