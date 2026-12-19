# ECO-THROTTLE: Monitor Throttle dan Proteksi Over Current

Penugasan Open Recruitment Divisi Electrical & Technology, KHAD TEAM UMY.

**Dibuat oleh:** Muhammad Gilang Gemilang

**Simulasi Wokwi:** https://wokwi.com/projects/483822601915277313

**Video demo:** https://drive.google.com/file/d/1bqQa9CjLAYp1DAH1QC0Q2YYrFbywpP0i/view?usp=drive_link

## Deskripsi Proyek
Unit informasi pengemudi untuk mobil hemat energi listrik. Potensiometer mewakili pedal gas. ESP32 membaca throttle, menghitung arus baterai simulasi (100% throttle = 30 A), menampilkannya di OLED, dan membunyikan buzzer saat terjadi over current.

## Komponen
| Komponen | Fungsi | Pin ESP32 |
|---|---|---|
| ESP32 DevKit | Mikrokontroler | - |
| Potensiometer | Throttle | GPIO 34 (ADC1) |
| OLED SSD1306 128x64 | Tampilan | SDA GPIO 21, SCL GPIO 22 |
| Buzzer | Alarm | GPIO 25 |

## Cara Kerja
1. ADC 12-bit (0-4095) dibaca, dirata-rata 10 sampel (moving average), diubah ke 0-100%, dengan deadzone 2% di bawah dan atas.
2. Arus target = throttle x 30 A. Arus mengikuti target secara bertahap (filter eksponensial) untuk meniru inersia motor.
3. Over current dengan histeresis: alarm aktif jika arus lebih dari 25 A dan baru mati jika arus di bawah 22 A.
4. Buzzer berbunyi putus-putus hanya saat over current.
5. OLED menampilkan persen throttle, bar, arus (1 desimal), dan banner OVERCURRENT yang berkedip.
6. Semua tugas dijadwalkan dengan `millis()`, tanpa `delay()`.
7. Serial Monitor mengeluarkan data CSV: waktu_ms, throttle_persen, arus_A, status.

## Tangkapan Layar
![Rangkaian](rangkaian.png)
![OLED normal](oled-normal.png)
![OLED over current](oled-overcurrent.png)

## Hasil Uji Skenario
Skenario 1 sampai 6 pada dokumen penugasan sudah diuji (lihat video demo).

## Bonus
- Output CSV di Serial Monitor.

## Kendala yang Dihadapi

1. **Tabel pin tidak ada di dokumen penugasan.** Dokumen menyebut "sesuai tabel pin di atas", tetapi tabelnya tidak ada. Saya memilih pin sendiri: potensiometer di GPIO 34 (ADC1), OLED di GPIO 21 dan 22 (pin I2C bawaan), dan buzzer di GPIO 25.

2. **Bingung cara memutar potensiometer di Wokwi.** Awalnya potensiometer tidak bisa digerakkan dan nilai di Serial Monitor selalu 0. Ternyata knob harus diklik lalu digeser saat simulasi sedang berjalan.

3. **Belum tahu letak Serial Monitor.** Saya mengira Serial Monitor adalah panel terpisah. Ternyata ia muncul di bagian bawah panel simulasi setelah simulasi dijalankan.

4. **Buzzer tidak berbunyi setelah program diganti.** Pada kode tes awal buzzer berbunyi, tetapi pada program final diam. Penyebabnya, buzzer memang hanya boleh berbunyi saat arus melebihi 25 A. Selain itu, karena ada efek lag, arus butuh sekitar 1 sampai 2 detik untuk menyusul throttle, sehingga alarm tidak langsung aktif.

5. **Skenario uji nomor 4 sulit diperagakan.** Pada throttle yang diturunkan terlalu cepat, arus langsung melewati 22 A ke bawah sehingga alarm mati sebelum arus sempat berhenti di sekitar 23 A. Solusinya, throttle diturunkan sedikit demi sedikit sambil menunggu arus menyusul. Ini juga membuktikan histeresis bekerja: alarm tetap aktif di 23 A karena belum di bawah 22 A.

6. **Angka arus tidak selalu bulat.** Pada throttle sekitar 50%, arus tampil 15.1 A, bukan tepat 15.0 A. Ini wajar karena posisi potensiometer tidak persis 50%, ADC memiliki resolusi terbatas, dan arus dihitung dari throttle.

7. **Kabel rangkaian saling bersilangan.** Awalnya kabel menumpuk sehingga sulit dilacak dan urutan pin komponen berbeda dengan rencana. Saya merapikannya dengan memindahkan dan memutar komponen, menekuk kabel, dan memberi warna berbeda untuk tiap fungsi.

## Penggunaan AI
Pengerjaan dibantu AI (Claude). Tangkapan layar prompt ada di folder `prompt_ai`.
