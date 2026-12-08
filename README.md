# Robot ESP32 Taksaka

Program ini digunakan untuk menjalankan robot karier berbasis **ESP32** yang punya fitur baca suhu tanpa sentuh (**MLX90614**), pencatat waktu (**RTC DS3231**), simpan log ke **MicroSD**, kontrol jarak jauh lewat **MQTT**, dan halaman web untuk cek/hapus file log di MicroSD.

---

## Fitur Utama
* **Kontrol Gerak & Capit (MQTT):** Mengatur gerak robot (maju, mundur, kiri, kanan, berhenti), lengan naik-turun (`servoNaik`), buka-tutup capit (`servoCapit`), dan kecepatan PWM.
* **Failsafe Otomatis:** Kalau koneksi terputus atau perintah tidak diperbarui lewat `1800 ms`, robot otomatis berhenti/netral supaya aman.
* **Atur WiFi Gampang (WiFiManager):** Bisa ganti jaringan WiFi/hotspot lewat portal `TIM_TAKSAKA_SETUP` tanpa perlu edit kode dan upload ulang.
* **Pantau Suhu & Peringatan:** Membaca suhu objek dan sekitar lewat sensor **MLX90614**, menyalakan LED indikator (`nyala >= 50°C`, `mati <= 49°C`), dan mengirim status hotspot ke Firebase jika suhu objek `>= 45°C`.
* **Simpan Log ke MicroSD:** Mencatat tanggal, jam, suhu objek, suhu sekitar, dan status kirim ke file `.csv` (seperti `/log1.csv`).
* **Kelola Log Lewat Browser:** Membuka server di port `8080` untuk melihat daftar file log, membaca isinya, atau menghapus file log dari MicroSD.

---

## Susunan Berkas
| Nama Berkas | Fungsi Singkat |
| :--- | :--- |
| `MLX.ino` | Program utama (`setup` dan `loop`) yang menghubungkan semua modul. |
| `Konfigurasi.h` | Pengaturan pin GPIO, batas suhu, interval waktu, PWM, dan status sistem. |
| `MqttControl.h` | Koneksi WiFiManager, MQTT (`broker.emqx.io`), cek `key`, telemetri, dan reset perintah saat *reconnect*. |
| `Robotkarier.h` | Kontrol motor DC, servo naik & capit, serta failsafe di *task* Core 1. |
| `Sensor.h` | Baca suhu sensor **MLX90614** dan atur nyala/mati LED suhu. |
| `Waktu.h` | Ambil tanggal dan waktu dari **RTC DS3231** (WIB). |
| `PenyimpananSD.h` | Buat file `.csv` baru, cek MicroSD, dan simpan data pengukuran. |
| `LogWeb.h` | Web server port `8080` (`/daftar`, `/lihat`, `/hapus`) untuk file log MicroSD. |
| `HotspotDosen.h` | Kirim status `hotspot` (`true`/`false`) ke Firebase berdasarkan suhu objek. |

---

## Pinout Singkat
| Komponen | Pin ESP32 |
| :--- | :--- |
| **MicroSD (`CS`)** | GPIO `5` *(SPI: SCK `18`, MISO `19`, MOSI `23`)* |
| **Sensor MLX90614 (`I2C`)** | SDA = GPIO `4`, SCL = GPIO `32` |
| **RTC DS3231 (`I2C`)** | SDA = GPIO `21`, SCL = GPIO `22` |
| **LED Suhu** | GPIO `15` |
| **Motor DC** | `IN1` `26`, `IN2` `27`, `IN3` `14`, `IN4` `13`, `ENA` `25`, `ENB` `33` |
| **Servo** | Servo Naik = GPIO `16`, Servo Capit = GPIO `17` |

---

## Library Arduino IDE
* `WiFiManager`
* `PubSubClient`
* `ArduinoJson`
* `ESP32Servo`
* `RTClib`
* `Adafruit MLX90614 Library`

---

## Cara Pakai
1. Buka **`MLX.ino`** di Arduino IDE (pastikan semua file `.h` berada di satu folder yang sama).
2. Pilih *board* **ESP32** dan *port* yang sesuai, lalu *upload* program.
3. Jika belum terhubung ke WiFi/hotspot, sambungkan perangkat ke WiFi **`TIM_TAKSAKA_SETUP`** untuk mengatur jaringan.
4. Buka *Serial Monitor* (`115200` baud) untuk memantau status modul, alamat IP, dan koneksi MQTT.
5. Untuk melihat file log di browser, akses `http://<IP_ESP32>:8080/daftar`.
