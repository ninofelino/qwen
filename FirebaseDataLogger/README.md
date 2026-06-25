# Arduino Firebase RTDB Data Logger

Library dan contoh aplikasi untuk melakukan data logging dari Arduino (ESP8266/ESP32) ke Firebase Realtime Database.

## Library yang Digunakan

Untuk menghubungkan Arduino ke Firebase RTDB, library yang paling populer dan stabil adalah:

### **Firebase-ESP8266** atau **Firebase-ESP32** oleh Mobizt

- **Repository GitHub**: [https://github.com/mobizt/Firebase-ESP8266](https://github.com/mobizt/Firebase-ESP8266) (untuk ESP8266)
- **Repository GitHub**: [https://github.com/mobizt/Firebase-ESP32](https://github.com/mobizt/Firebase-ESP32) (untuk ESP32)
- **Fitur**:
  - Mendukung Firebase Realtime Database
  - Mendukung autentikasi dengan API Key, Service Account, atau Email/Password
  - Support untuk read, write, update, delete data
  - Mendukung streaming data real-time
  - Kompatibel dengan Arduino IDE

### Cara Instalasi Library

1. Buka Arduino IDE
2. Masuk ke **Sketch** → **Include Library** → **Manage Libraries**
3. Cari **"Firebase ESP8266 and ESP32"** oleh **Mobizt**
4. Klik **Install**

Atau instal manual:
1. Download library dari GitHub
2. Extract ke folder `libraries` di Arduino IDE
3. Restart Arduino IDE

---

## Persiapan Firebase

### 1. Buat Project Firebase
1. Buka [Firebase Console](https://console.firebase.google.com/)
2. Klik **Add Project**
3. Beri nama project Anda
4. Nonaktifkan Google Analytics (opsional)
5. Klik **Create Project**

### 2. Aktifkan Realtime Database
1. Di sidebar kiri, pilih **Build** → **Realtime Database**
2. Klik **Create Database**
3. Pilih lokasi database (us-east-1 untuk performa terbaik)
4. Pilih **Start in Test Mode** (untuk development)
5. Klik **Enable**

### 3. Dapatkan Kredensial
1. Buka **Project Settings** (ikon gear di samping Project Overview)
2. Scroll ke bawah ke bagian **Your apps**
3. Klik ikon **Web** (</>)
4. Beri nama app, lalu klik **Register app**
5. Salin **Database URL** (contoh: `https://your-project-id.firebaseio.com`)
6. Salin **API Key** dari konfigurasi Firebase SDK

### 4. Konfigurasi Keamanan Database (Test Mode)
Untuk testing, atur rules seperti ini:
```json
{
  "rules": {
    ".read": true,
    ".write": true
  }
}
```

**PENTING**: Untuk production, ubah rules menjadi lebih aman!

---

## Contoh Aplikasi: Data Logger Suhu dan Kelembaban

Berikut adalah contoh lengkap aplikasi data logger menggunakan sensor DHT11/DHT22 yang mengirim data ke Firebase RTDB setiap 10 detik.

### Wiring Diagram

```
DHT11/DHT22 to ESP8266/ESP32:
- VCC  → 3.3V
- GND  → GND
- DATA → GPIO4 (D2 pada NodeMCU)
```

### Kode Program

Lihat file `src/DataLogger.ino` untuk kode lengkap.

### Fitur Contoh Aplikasi

1. **Koneksi WiFi** - Auto reconnect jika terputus
2. **Baca Sensor** - Membaca suhu dan kelembaban dari DHT11/DHT22
3. **Upload ke Firebase** - Menyimpan data ke RTDB dengan timestamp
4. **LED Status** - Indikator status koneksi
5. **Error Handling** - Penanganan error yang robust

### Struktur Data di Firebase

```
firebase-rtdb-root/
└── sensor_data/
    ├── temperature/
    │   ├── 2024-01-15/
    │   │   ├── 10_30_00: { "value": 28.5, "unit": "C" }
    │   │   └── 10_30_10: { "value": 28.6, "unit": "C" }
    │   └── ...
    ├── humidity/
    │   ├── 2024-01-15/
    │   │   ├── 10_30_00: { "value": 65.2, "unit": "%" }
    │   │   └── 10_30_10: { "value": 65.0, "unit": "%" }
    │   └── ...
    └── last_update: "2024-01-15T10:30:10Z"
```

---

## Troubleshooting

### Masalah Umum dan Solusi

1. **Connection Failed**
   - Pastikan WiFi credentials benar
   - Cek koneksi internet
   - Verifikasi Database URL

2. **Permission Denied**
   - Periksa Firebase Database Rules
   - Pastikan API Key benar

3. **Memory Full (ESP8266)**
   - Kurangi frekuensi pengiriman data
   - Gunakan ESP32 untuk memori lebih besar

4. **SSL Verification Failed**
   - Update library ke versi terbaru
   - Set waktu yang benar pada device

---

## Tips Optimasi

1. **Batch Writing**: Kumpulkan beberapa data sebelum dikirim
2. **Deep Sleep**: Gunakan mode deep sleep untuk hemat daya
3. **Local Caching**: Simpan data lokal jika Firebase down
4. **Data Compression**: Kompres data jika payload besar

---

## License

Contoh kode ini bersifat open source dan dapat dimodifikasi sesuai kebutuhan.

---

## Referensi

- [Firebase ESP8266 Documentation](https://github.com/mobizt/Firebase-ESP8266)
- [Firebase ESP32 Documentation](https://github.com/mobizt/Firebase-ESP32)
- [Firebase Realtime Database Docs](https://firebase.google.com/docs/database)
- [DHT Sensor Library](https://github.com/adafruit/DHT-sensor-library)
