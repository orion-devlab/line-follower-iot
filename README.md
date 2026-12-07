<div align="center">

# Robot Line Follower IoT

### Kontrol Lewat HP dengan ESP32 dan MIT App Inventor (Bluetooth BLE)

*Tutorial lengkap langkah demi langkah*

**Tugas Besar Laboratorium Teknik Fisika I**

---

**by Ashar Hafid Nurqolby**
Laboratorium Teknik Fisika I
Teknik Fisika, Institut Teknologi Sumatera (ITERA)

---

<img src="images/tampilan-awal.jpg" width="240" alt="Halaman awal aplikasi"> &nbsp;&nbsp; <img src="images/tampilan-dashboard.jpg" width="240" alt="Dashboard aplikasi">

</div>

---

## Daftar Isi

1. [Pengenalan Proyek](#1-pengenalan-proyek)
2. [Alat dan Bahan](#2-alat-dan-bahan)
3. [Rangkaian Kabel](#3-rangkaian-kabel)
4. [Bagian A: Memprogram ESP32](#4-bagian-a-memprogram-esp32)
5. [Bagian B: Membuat Aplikasi di MIT App Inventor](#5-bagian-b-membuat-aplikasi-di-mit-app-inventor)
6. [Cara Menggunakan Aplikasi](#6-cara-menggunakan-aplikasi)
7. [Fungsi Setiap Bagian Aplikasi](#7-fungsi-setiap-bagian-aplikasi)
8. [Cara Kerja Mode Auto dan Kalibrasi](#8-cara-kerja-mode-auto-dan-kalibrasi)
9. [Daftar Perintah Bluetooth](#9-daftar-perintah-bluetooth)
10. [Mengatasi Masalah](#10-mengatasi-masalah)
11. [Catatan Keselamatan](#11-catatan-keselamatan)

---

## 1. Pengenalan Proyek

### Apa yang kita buat?

Kita membuat **robot line follower**, yaitu robot yang bisa berjalan mengikuti garis (misalnya garis hitam di lantai putih). Bedanya dengan robot biasa, robot ini bisa **dikendalikan dari HP Android**. Lewat aplikasi, kamu bisa:

- menyalakan dan mematikan daya motor robot (**ON / OFF**),
- memilih mode **AUTO** (robot jalan sendiri mengikuti garis) atau **MANUAL** (robot kamu kendalikan sendiri),
- menggerakkan robot maju, mundur, kiri, dan kanan,
- mengatur kecepatan setiap motor secara terpisah,
- melihat kondisi sensor robot secara langsung di layar HP.

### Cara kerjanya secara singkat

```
   HP Android                     ESP32                         Robot
 (Aplikasi MIT)  ---Bluetooth--->  (otak robot)  --->  Driver L298N --> Motor kiri dan kanan
                 <---status-----        |         --->  Relay (saklar daya motor)
                                        |
                                 Sensor garis (kiri, tengah, kanan)
```

1. Kamu menekan tombol di aplikasi.
2. Aplikasi mengirim **pesan teks pendek** lewat Bluetooth, misalnya `ON` atau `F`.
3. ESP32 membaca pesan itu lalu mengatur motor dan relay.
4. Setiap 0,3 detik ESP32 mengirim balik **status robot** (relay, mode, dan kondisi sensor) supaya tampil di layar HP.

### Istilah yang perlu kamu tahu

| Istilah | Penjelasan sederhana |
|---|---|
| **ESP32** | Papan mikrokontroler, ibarat "otak" robot. Sudah punya Bluetooth dan WiFi. |
| **BLE** (Bluetooth Low Energy) | Jenis Bluetooth hemat daya. Tidak perlu *pairing* di pengaturan HP, cukup pilih perangkat dari dalam aplikasi. |
| **MIT App Inventor** | Website untuk membuat aplikasi Android dengan cara menyusun blok, tanpa perlu menulis kode. |
| **Ekstensi (.aix)** | Tambahan fitur untuk MIT App Inventor. Di sini kita memakai ekstensi **BluetoothLE** karena bawaan MIT hanya mendukung Bluetooth klasik. |
| **L298N** | Driver motor. ESP32 tidak kuat memutar motor langsung, jadi L298N yang menyalurkan daya ke motor. |
| **PWM** | Cara mengatur kecepatan motor dengan menyalakan dan mematikan daya sangat cepat. Nilainya 0 (diam) sampai 255 (paling cepat). |
| **Relay** | Saklar elektronik. Di proyek ini relay memutus atau menyambung daya ke motor. |
| **Sensor TCRT5000** | Sensor inframerah yang membedakan permukaan gelap dan terang, dipakai untuk mendeteksi garis. |

---

## 2. Alat dan Bahan

### Perangkat keras

| No | Komponen | Jumlah | Keterangan |
|---|---|---|---|
| 1 | ESP32 DevKit (WROOM-32, 30 pin) | 1 | Otak robot |
| 2 | Driver motor L298N | 1 | Penggerak motor |
| 3 | Motor DC gearbox kuning + roda | 2 | Penggerak kiri dan kanan |
| 4 | Sensor IR TCRT5000 (modul, output digital DO) | 3 | Posisi kiri, tengah, kanan |
| 5 | Modul relay 1 channel | 1 | Saklar daya motor |
| 6 | Baterai 7,4 V (2 x 18650) + holder | 1 | Sumber daya |
| 7 | Buck converter 5 V (misalnya MP1584) | 1 | Daya ESP32 dan relay |
| 8 | Saklar utama | 1 | Pemutus daya total |
| 9 | Roda bebas (ball caster) | 1 | Penyangga roda ketiga |
| 10 | Kabel jumper, breadboard atau PCB lubang | secukupnya | Penghubung |
| 11 | Kabel USB data | 1 | Upload program |

### Perangkat lunak

- **Arduino IDE 2.x** (untuk memprogram ESP32)
- **Akun Google** (untuk login ke MIT App Inventor)
- **HP Android** (Android 8 ke atas, disarankan Android 12 ke atas)
- **File ekstensi BluetoothLE** (`edu.mit.appinventor.ble-20240822.aix`)

> [!NOTE]
> Aplikasi ini hanya untuk **Android**. Ekstensi BluetoothLE dari MIT App Inventor tidak mendukung iPhone.

---

## 3. Rangkaian Kabel

> [!WARNING]
> Rakit dalam keadaan **baterai belum tersambung**. Setelah semua kabel dicek ulang, baru sambungkan baterai.

### 3.1 Sambungan pin

Nomor pin di bawah adalah **nomor GPIO**, sama persis dengan yang tertulis di kode (`D25` di board artinya GPIO25).

**ESP32 ke driver L298N**

| Pin L298N | Pin ESP32 | Fungsi |
|---|---|---|
| ENA | D25 | Kecepatan (PWM) motor kiri |
| IN1 | D26 | Arah motor kiri |
| IN2 | D27 | Arah motor kiri |
| ENB | D14 | Kecepatan (PWM) motor kanan |
| IN3 | D33 | Arah motor kanan |
| IN4 | D32 | Arah motor kanan |
| GND | GND | Ground bersama |

> Lepas dulu **jumper kecil di ENA dan ENB** pada modul L298N. Kalau jumper masih terpasang, kecepatan motor tidak bisa diatur dari ESP32.

**ESP32 ke sensor garis**

| Sensor | Pin DO ke ESP32 | VCC | GND |
|---|---|---|---|
| Kiri | D34 | 3V3 | GND |
| Tengah | D35 | 3V3 | GND |
| Kanan | VN (GPIO39) | 3V3 | GND |

Pin `VN` adalah nama yang tercetak di board untuk GPIO39. Sensor dihubungkan ke **3V3** (bukan 5 V) agar tegangan output sensor aman untuk ESP32.

**ESP32 ke relay**

| Pin relay | Sambungan |
|---|---|
| VCC | 5 V (dari buck converter) |
| GND | GND |
| IN | D23 |

### 3.2 Jalur daya

Bagian ini paling sering salah, jadi perhatikan baik-baik.

<div align="center">
<img src="images/jalur-daya.png" width="650" alt="Diagram jalur daya robot line follower">
</div>

**Mengapa relay hanya memutus daya motor?**
Kalau relay memutus semua daya, ESP32 ikut mati dan kamu tidak bisa menyalakan robot lagi lewat HP. Karena itu ESP32 mendapat daya dari buck converter yang terpisah dari jalur relay, sehingga ESP32 dan Bluetooth tetap hidup saat motor dimatikan.

> [!IMPORTANT]
> Jangan ambil daya ESP32 dari pin 5V milik L298N. Pin itu ikut mati saat relay OFF.

---

## 4. Bagian A: Memprogram ESP32

### Langkah 1: Pasang Arduino IDE

1. Buka <https://www.arduino.cc/en/software>.
2. Unduh **Arduino IDE 2.x** sesuai sistem operasi kamu, lalu pasang seperti aplikasi biasa.

### Langkah 2: Tambahkan board ESP32

1. Buka Arduino IDE, pilih menu **File > Preferences**.
2. Pada kolom **Additional boards manager URLs**, tempel alamat ini:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Klik **OK**.
4. Buka **Tools > Board > Boards Manager**.
5. Ketik `esp32` di kolom pencarian.
6. Pasang **esp32 by Espressif Systems**. Gunakan **versi 3.x** karena kode ini ditulis untuk versi tersebut.

Library BLE (`BLEDevice`, `BLEServer`, dan lainnya) sudah ikut terpasang bersama board ini, jadi **tidak perlu menginstal library tambahan**.

### Langkah 3: Hubungkan ESP32 ke komputer

1. Sambungkan ESP32 ke komputer dengan **kabel USB data**. Sebagian kabel hanya untuk mengisi daya dan tidak bisa dipakai upload.
2. Buka **Tools > Port** dan pilih port yang muncul (misalnya `COM3`).
3. Kalau port tidak muncul, pasang driver USB. Board ESP32 biasanya memakai chip **CP2102** atau **CH340**. Cari "driver CP2102" atau "driver CH340" lalu pasang.

### Langkah 4: Buka dan upload kode

1. Buka file [`firmware/32Wroom/32Wroom.ino`](firmware/32Wroom/32Wroom.ino).
2. Pastikan folder sketch bernama **`32Wroom`** (sama dengan nama file `.ino`). Arduino IDE mewajibkan ini.
3. Pilih **Tools > Board > esp32 > ESP32 Dev Module**.
4. Klik tombol **Upload** (ikon panah ke kanan).
5. Kalau muncul tulisan `Connecting........`, **tahan tombol BOOT** di board sampai proses upload dimulai, lalu lepas.
6. Tunggu sampai muncul tulisan **Done uploading**.

> Kalau muncul error **"Sketch too big"**, ubah **Tools > Partition Scheme** menjadi **Huge APP (3MB No OTA/1MB SPIFFS)**, lalu upload lagi.

### Langkah 5: Cek hasilnya

1. Buka **Tools > Serial Monitor**.
2. Ubah kecepatan di pojok kanan bawah menjadi **115200 baud**.
3. Tekan tombol **EN** (reset) di board.
4. Harus muncul tulisan:
   ```
   BLE siap: LineFollower_WROOM
   ```

Tulisan itu artinya ESP32 sudah siap dicari oleh HP dengan nama **LineFollower_WROOM**.

### Bagian kode yang boleh kamu ubah

| Baris di kode | Fungsi | Kapan diubah |
|---|---|---|
| `LINE_ON_HIGH = true` | Menentukan sensor bernilai HIGH saat di atas garis | Ubah ke `false` kalau robot malah menjauhi garis |
| `RELAY_ACTIVE_LOW = true` | Jenis modul relay | Ubah ke `false` kalau relay menyala terbalik (ON jadi mati) |
| `baseSpeed = 150` | Kecepatan awal saat ESP32 baru menyala | Sesuaikan dengan kebutuhan |
| `calL = 100`, `calR = 100` | Kalibrasi awal motor kiri dan kanan (%) | Isi dengan hasil kalibrasi kamu |
| `BLEDevice::init("LineFollower_WROOM")` | Nama perangkat yang muncul di HP | Ganti kalau ingin nama lain |

---

## 5. Bagian B: Membuat Aplikasi di MIT App Inventor

Bagian ini dibuat sangat rinci. Ikuti urutannya dari atas ke bawah dan jangan loncat.

### Langkah 1: Buka MIT App Inventor dan buat project

1. Buka <https://ai2.appinventor.mit.edu>.
2. Klik **Create Apps!** lalu masuk dengan akun Google.
3. Klik **Start new project**.
4. Isi nama project dengan **`LineFollowerIoT`** (tanpa spasi), lalu klik **OK**.

Kamu akan masuk ke halaman **Designer**. Ada dua tab penting di pojok kanan atas: **Designer** (untuk menata tampilan) dan **Blocks** (untuk menyusun logika).

### Langkah 2: Pasang ekstensi BluetoothLE

1. Unduh file ekstensi dari <https://mit-cml.github.io/extensions/>. Cari **BluetoothLE**, lalu klik tombol **Download .aix File** tepat di bawah judulnya. Hasilnya file `edu.mit.appinventor.ble-20240822.aix`.
2. Kembali ke MIT App Inventor, lihat panel **Palette** di sebelah kiri.
3. Gulir ke bagian paling bawah sampai ketemu kategori **Extension**, klik untuk membukanya.
4. Klik **Import extension**.
5. Klik **Choose File**, pilih file `.aix` tadi, lalu klik **Import**.
6. Sekarang di kategori Extension akan muncul komponen **BluetoothLE**.

> [!NOTE]
> Ekstensi ini terpasang **per project**. Kalau suatu saat kamu membuat project baru, ekstensinya harus diimpor lagi.

### Langkah 3: Buat halaman awal (Screen1)

Aplikasi ini punya dua halaman. **Screen1** adalah halaman sambutan dengan tombol **MULAI**.

<div align="center">
<img src="images/tampilan-awal.jpg" width="240" alt="Halaman awal">
</div>

**Pengaturan Screen1** (klik `Screen1` di panel Components, lihat panel Properties di kanan):

| Properti | Nilai |
|---|---|
| AppName | `LineFollowerIoT` |
| Title | `Line Follower IoT` |
| ScreenOrientation | `Portrait` |
| AlignHorizontal | `Center : 3` |
| BackgroundImage | gambar latar pilihanmu (opsional) |

**Menambahkan gambar latar dan logo (opsional):**
1. Di panel **Media** (kiri bawah), klik **Upload File** dan pilih gambar.
2. Untuk latar, pilih properti **BackgroundImage** pada Screen1 lalu pilih gambar yang tadi diunggah.
3. Untuk logo atau judul, seret komponen **Image** dari Palette (kategori User Interface) ke layar, lalu isi properti **Picture**.

**Menambahkan tombol MULAI:**
1. Seret komponen **Button** dari Palette ke layar.
2. Ubah namanya (klik komponen, lalu **Rename**) menjadi `Btn_Mulai`.
3. Atur properti: **Text** = `MULAI`, **FontBold** dicentang, **BackgroundColor** = biru, **TextColor** = putih.

**Blok untuk tombol Btn_Mulai:**
1. Klik tab **Blocks**.
2. Klik `Btn_Mulai` di panel kiri, seret blok **when Btn_Mulai.Click**.
3. Klik **Control**, seret blok **open another screen screenName** dan tempelkan di dalam blok tadi.
4. Klik **Text**, seret blok teks kosong (tanda kutip) ke lubang `screenName`, lalu ketik **`Screen2`**.

<div align="center">
<img src="images/blok-screen1.png" width="420" alt="Blok tombol Screen1">
</div>

```
when MULAI.Click
do  open another screen   screenName: "Screen2"
```

### Langkah 4: Tambah halaman dashboard (Screen2)

1. Kembali ke tab **Designer**.
2. Di bagian atas, klik tombol **Add Screen...**.
3. Isi nama **`Screen2`**, lalu klik **OK**.
4. Sekarang kamu bekerja di Screen2. Kamu bisa berpindah halaman lewat menu dropdown nama screen di bagian atas.

**Pengaturan Screen2:**

| Properti | Nilai |
|---|---|
| Title | `Line Follower IoT` |
| Scrollable | **Dicentang** (supaya layar bisa digeser ke bawah) |
| ScreenOrientation | `Portrait` |
| AlignHorizontal | `Center : 3` |
| BackgroundImage | gambar latar (opsional) |

### Langkah 5: Susun tampilan dashboard

<div align="center">
<img src="images/tampilan-dashboard.jpg" width="260" alt="Dashboard">
</div>

**Aturan penting:** nama komponen harus **sama persis** dengan tabel di bawah, karena blok-blok yang akan kita buat memanggil nama-nama ini. Cara mengganti nama: klik komponen di panel **Components**, lalu klik tombol **Rename**.

Seret komponen dari **Palette** ke layar sesuai urutan dari atas ke bawah.

**Bagian koneksi**

| Komponen (kategori Palette) | Nama | Pengaturan |
|---|---|---|
| HorizontalArrangement (Layout) | `Baris_Koneksi` | Width = Fill parent |
| ListPicker (User Interface), taruh di dalam `Baris_Koneksi` | `ListPicker1` | Text = `Pilih Perangkat`, Width = 70 percent |
| Button, taruh di dalam `Baris_Koneksi` | `Putus` | Text = `Putus` |
| Label | `Status` | Text = `Status : Terputus`, FontBold dicentang, TextColor = putih, Width = Fill parent, TextAlignment = center |

**Bagian ON, OFF, dan mode**

| Komponen | Nama | Pengaturan |
|---|---|---|
| HorizontalArrangement | `Baris_Power` | Width = Fill parent |
| Button di dalam `Baris_Power` | `ON` | Text = `ON`, BackgroundColor = hijau, Width = 45 percent |
| Button di dalam `Baris_Power` | `OFF` | Text = `OFF`, BackgroundColor = merah, TextColor = putih, Width = 45 percent |
| HorizontalArrangement | `Baris_Mode` | Width = Fill parent |
| Button di dalam `Baris_Mode` | `Auto` | Text = `AUTO`, BackgroundColor = biru, TextColor = putih, Width = 45 percent |
| Button di dalam `Baris_Mode` | `Manual` | Text = `MANUAL`, BackgroundColor = abu-abu, TextColor = putih, Width = 45 percent |

**Bagian status robot**

| Komponen | Nama | Pengaturan |
|---|---|---|
| Label | `Sensor` | Text = `Menunggu data...`, TextColor = putih, Width = Fill parent, TextAlignment = center |

**Bagian tombol arah**

1. Seret **TableArrangement** (kategori Layout) ke layar. Atur **Columns = 3** dan **Rows = 3**.
2. Letakkan tombol ke dalam kotak (sel) tabel dengan posisi seperti gambar:

```
 [ kosong ]   [ Maju ]    [ kosong ]
 [  Kiri   ]  [ Stop ]    [ Kanan   ]
 [ kosong ]   [ Mundur ]  [ kosong ]
```

| Nama | Text | Warna | Ukuran |
|---|---|---|---|
| `Maju` | `▲` | Cyan | Width dan Height sekitar 80 sampai 100 pixel |
| `Kiri` | `◄` | Cyan | sama |
| `Stop` | `■` | Merah | sama |
| `Kanan` | `►` | Cyan | sama |
| `Mundur` | `▼` | Cyan | sama |

**Bagian slider (pengatur motor dan kecepatan)**

Untuk setiap pasangan, seret satu **Label** lalu satu **Slider** (kategori User Interface), dan beri Width = Fill parent.

| Label (nama, Text awal) | Slider (nama) | MinValue | MaxValue | ThumbPosition |
|---|---|---|---|---|
| `Motor_Kiri`, `Motor Kiri:0` | `PWM_Kiri` | `-255` | `255` | `0` |
| `Motor_Kanan`, `Motor Kanan:0` | `PWM_Kanan` | `-255` | `255` | `0` |
| `Kecepatan`, `Kecepatan:150` | `Nilai_Kecepatan` | `0` | `255` | `150` |
| `Kalibrasi_Kiri`, `Kalibrasi Kiri : 100%` | `Kal_Kiri` | `0` | `100` | `100` |
| `Kalibrasi_Kanan`, `Kalibrasi Kanan : 100%` | `Kal_Kanan` | `0` | `100` | `100` |

Atur **TextColor** semua label menjadi putih dan **TextAlignment** center supaya terbaca di latar gelap.

> Nilai awal kecepatan sengaja `150` agar sama dengan nilai awal di kode ESP32.

**Komponen yang tidak terlihat**

| Komponen | Nama | Keterangan |
|---|---|---|
| BluetoothLE (kategori Extension) | `BluetoothLE1` | Wajib. Seret ke layar, otomatis muncul di bagian bawah sebagai komponen tak terlihat |
| Notifier (User Interface) | `Notifier1` | Untuk menampilkan pesan error |

> [!NOTE]
> Kalau di projectmu masih ada komponen **Clock1** dan **BluetoothClient1** dari percobaan sebelumnya (Bluetooth klasik), keduanya tidak dipakai dan boleh dihapus.

### Langkah 6: Susun blok program (tab Blocks)

Sekarang pindah ke tab **Blocks** di pojok kanan atas. Pastikan kamu berada di **Screen2**.

**Cara kerja dasar membuat blok:**
- Klik nama komponen di panel kiri (misalnya `ON`), lalu seret blok yang muncul ke area kerja.
- Blok akan **menempel** kalau didekatkan ke blok lain sampai terdengar "klik".
- Blok teks ada di kategori **Text** (bentuknya tanda kutip). Klik di dalam blok untuk mengetik.
- Blok `join` (kategori Text) dipakai untuk menggabungkan beberapa teks.
- Blok `round` ada di kategori **Math**.
- Blok variabel ada di kategori **Variables**.
- Tulisan `"\n"` diketik langsung di dalam blok teks. Itu artinya "baris baru", dan ini penting karena ESP32 membaca perintah baris demi baris.

Berikut hasil akhirnya (dibagi dua gambar), lalu penjelasan per kelompok di bawahnya.

<div align="center">
<img src="images/blok-bagian-1.png" alt="Susunan blok bagian 1">
<br><br>
<img src="images/blok-bagian-2-ble.png" alt="Susunan blok bagian 2: BLE">
</div>

---

#### Kelompok 1: Variabel global

Klik **Variables**, seret blok **initialize global name to**, ganti namanya, lalu isi nilainya. Buat lima variabel:

```
initialize global SERVICE_UUID to  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
initialize global RX_UUID      to  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
initialize global TX_UUID      to  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
initialize global data         to  ""                  (blok teks kosong)
initialize global bagian       to  create empty list   (kategori Lists)
```

**Penjelasan:**
- `SERVICE_UUID`, `RX_UUID`, dan `TX_UUID` adalah "alamat" jalur komunikasi Bluetooth. Nilainya **harus sama persis** dengan yang ada di kode ESP32.
- `RX_UUID` adalah jalur tempat **HP menulis perintah** ke ESP32.
- `TX_UUID` adalah jalur tempat **ESP32 mengirim status** ke HP.
- `data` dan `bagian` dipakai untuk menampung dan memecah status yang diterima.

> [!WARNING]
> Salah satu karakter saja pada UUID sudah membuat aplikasi tidak bisa berkomunikasi dengan robot. Salin dan tempel dari tabel di atas, jangan mengetik manual.

---

#### Kelompok 2: Meminta izin Bluetooth

Android 12 ke atas mewajibkan izin sebelum memakai Bluetooth.

```
when Screen2.Initialize
do  call Screen2.AskForPermission   permissionName: "android.permission.BLUETOOTH_CONNECT"
    call Screen2.AskForPermission   permissionName: "android.permission.BLUETOOTH_SCAN"
```

Blok `AskForPermission` ada di panel kiri pada `Screen2`. Teks izin diketik persis seperti di atas. Saat aplikasi pertama kali dibuka, HP akan menampilkan jendela izin. Pilih **Izinkan**.

---

#### Kelompok 3: Prosedur `kirim`

Ini adalah "jalur pengiriman" yang dipakai semua tombol, jadi kita cukup membuatnya sekali.

1. Klik **Procedures**, seret blok **to procedure do**.
2. Ganti nama `procedure` menjadi **`kirim`**.
3. Klik ikon **roda gigi biru** di blok itu, seret `input: x` ke dalam, lalu ganti namanya menjadi **`teks`**.
4. Susun isinya seperti ini:

```
to kirim (teks)
do  if   BluetoothLE1.IsDeviceConnected
    then call BluetoothLE1.WriteStrings
            serviceUuid:  get global SERVICE_UUID
            characteristicUuid: get global RX_UUID
            utf16:        false
            values:       join( get teks , "\n" )
```

**Penjelasan:** prosedur ini mengecek dulu apakah HP sedang terhubung. Kalau ya, pesan dikirim ke ESP32 dengan tambahan baris baru (`\n`) di belakangnya.

---

#### Kelompok 4: Mencari dan menyambung ke robot

```
when ListPicker1.BeforePicking
do  call BluetoothLE1.StartScanning

when BluetoothLE1.DeviceFound
do  set ListPicker1.Elements to
        split text:  BluetoothLE1.DeviceList
              at:    "\n"

when ListPicker1.AfterPicking
do  call BluetoothLE1.StopScanning
    call BluetoothLE1.Connect   index: ListPicker1.SelectionIndex
```

**Penjelasan:**
- Saat tombol **Pilih Perangkat** ditekan, HP mulai mencari perangkat BLE di sekitar.
- Setiap ada perangkat ditemukan, daftarnya dimasukkan ke ListPicker.
- Setelah kamu memilih satu perangkat, pencarian dihentikan lalu HP menyambung ke perangkat tersebut.

---

#### Kelompok 5: Saat terhubung

```
when BluetoothLE1.Connected
do  set Status.Text to "Status : Terhubung"
    call BluetoothLE1.RegisterForStrings
            serviceUuid:        get global SERVICE_UUID
            characteristicUuid: get global TX_UUID
            utf16:              false
```

**Penjelasan:** begitu tersambung, tulisan status berubah dan HP "berlangganan" ke jalur `TX_UUID`. Artinya HP siap menerima status dari robot. **Tanpa blok ini, tulisan status sensor tidak akan pernah muncul.**

---

#### Kelompok 6: Menerima dan menampilkan status robot

ESP32 mengirim teks seperti `ST:ON,AUTO,010`. Blok ini memecahnya lalu menampilkannya.

```
when BluetoothLE1.StringsReceived (serviceUuid, characteristicUuid, stringValues)
do  set global data to
        replace all text:
            text:        trim( select list item  list: get stringValues  index: 1 )
            segment:     "ST:"
            replacement: ""
    set global bagian to
        split text:  get global data
              at:    ","
    if   length of list  list: get global bagian  =  3
    then set Sensor.Text to
            join(  "Relay:",
                   select list item  list: get global bagian  index: 1,
                   " | Mode:",
                   select list item  list: get global bagian  index: 2,
                   "\nSensor (Ki-Te-Ka):",
                   select list item  list: get global bagian  index: 3 )
```

**Penjelasan langkah demi langkah** (contoh pesan `ST:ON,AUTO,010`):

1. Ambil teks yang diterima, lalu hapus bagian `ST:` sehingga tersisa `ON,AUTO,010`.
2. Pecah teks pada tanda koma sehingga jadi tiga bagian: `ON`, `AUTO`, `010`.
3. Cek dulu bahwa jumlahnya memang tiga (supaya tidak error kalau ada data yang terpotong).
4. Tampilkan di label `Sensor`:
   ```
   Relay:ON | Mode:AUTO
   Sensor (Ki-Te-Ka):010
   ```

> [!NOTE]
> Kalau di workspace-mu ada blok **Clock1.Timer** yang berwarna abu-abu (nonaktif) dan memakai `BluetoothClient1`, itu sisa versi lama. Blok itu tidak dipakai lagi dan boleh dihapus.

---

#### Kelompok 7: Tombol ON, OFF, AUTO, dan MANUAL

```
when ON.Click
do  call kirim  teks: "ON"

when OFF.Click
do  call kirim  teks: "OFF"
    set PWM_Kiri.ThumbPosition   to 0
    set PWM_Kanan.ThumbPosition  to 0

when Auto.Click
do  call kirim  teks: "MODE:A"

when Manual.Click
do  call kirim  teks: "MODE:M"
    set PWM_Kiri.ThumbPosition   to 0
    set PWM_Kanan.ThumbPosition  to 0
```

Pada tombol **OFF** dan **MANUAL**, posisi slider dikembalikan ke 0 supaya tampilan di HP sama dengan kondisi robot yang berhenti.

---

#### Kelompok 8: Tombol arah

Tombol arah memakai event **TouchDown** (saat jari menekan) dan **TouchUp** (saat jari dilepas), **bukan Click**. Dengan begitu robot hanya bergerak selama tombol ditahan dan langsung berhenti saat dilepas.

```
when Maju.TouchDown     do call kirim teks: "F"
when Maju.TouchUp       do call kirim teks: "STOP"

when Mundur.TouchDown   do call kirim teks: "B"
when Mundur.TouchUp     do call kirim teks: "STOP"

when Kiri.TouchDown     do call kirim teks: "LEFT"
when Kiri.TouchUp       do call kirim teks: "STOP"

when Kanan.TouchDown    do call kirim teks: "RIGHT"
when Kanan.TouchUp      do call kirim teks: "STOP"

when Stop.Click         do call kirim teks: "STOP"
```

---

#### Kelompok 9: Slider

```
when PWM_Kiri.PositionChanged (thumbPosition)
do  call kirim  teks: join( "L:", round( get thumbPosition ) )
    set Motor_Kiri.Text to join( "Motor Kiri:", round( get thumbPosition ) )

when PWM_Kanan.PositionChanged (thumbPosition)
do  call kirim  teks: join( "R:", round( get thumbPosition ) )
    set Motor_Kanan.Text to join( "Motor Kanan:", round( get thumbPosition ) )

when Nilai_Kecepatan.PositionChanged (thumbPosition)
do  call kirim  teks: join( "V:", round( get thumbPosition ) )
    set Kecepatan.Text to join( "Kecepatan:", round( get thumbPosition ) )

when Kal_Kiri.PositionChanged (thumbPosition)
do  call kirim  teks: join( "CL:", round( get thumbPosition ) )
    set Kalibrasi_Kiri.Text to join( "Kalibrasi Kiri:", round( get thumbPosition ), "%" )

when Kal_Kanan.PositionChanged (thumbPosition)
do  call kirim  teks: join( "CR:", round( get thumbPosition ) )
    set Kalibrasi_Kanan.Text to join( "Kalibrasi Kanan:", round( get thumbPosition ), "%" )
```

**Mengapa memakai `round`?** Slider menghasilkan angka desimal seperti `127.4`. Blok `round` membulatkannya jadi `127` supaya ESP32 menerima bilangan bulat.

---

#### Kelompok 10: Memutus koneksi, tombol Back, dan error

```
when Putus.Click
do  call BluetoothLE1.Disconnect
    set Status.Text to "Status : Terputus"

when Screen2.BackPressed
do  if   BluetoothLE1.IsDeviceConnected
    then call kirim  teks: "STOP"
         call BluetoothLE1.Disconnect
    close screen

when Screen2.ErrorOccurred (component, functionName, errorNumber, message)
do  call Notifier1.ShowAlert  notice: get message
```

**Penjelasan:**
- Tombol **Putus** memutus koneksi secara manual.
- Saat tombol **Back** HP ditekan, aplikasi mengirim `STOP` supaya robot berhenti dulu, memutus koneksi, lalu menutup halaman. Ini pengaman agar robot tidak terus melaju kalau kamu keluar dari aplikasi.
- Kalau terjadi error, pesannya muncul sebagai kotak peringatan.

---

### Langkah 7: Pasang aplikasi di HP

Ada dua cara. Untuk ekstensi Bluetooth, **cara 1 (APK) lebih disarankan** karena lebih stabil dalam urusan izin.

**Cara 1: Membuat APK (disarankan)**

1. Klik menu **Build > Android App (.apk)**.
2. Tunggu proses selesai (sekitar 1 sampai 3 menit).
3. Muncul kode QR dan tombol unduh. Pindai QR dengan HP, atau unduh file `.apk` lalu kirim ke HP.
4. Buka file `.apk` di HP. Kalau diminta, izinkan **Install dari sumber tidak dikenal**.
5. Selesai. Aplikasi muncul di daftar aplikasi HP.

**Cara 2: Lewat MIT AI2 Companion (untuk uji cepat)**

1. Pasang aplikasi **MIT AI2 Companion** dari Play Store.
2. Di MIT App Inventor, klik **Connect > AI Companion**.
3. Pindai kode QR yang muncul memakai aplikasi Companion.

---

## 6. Cara Menggunakan Aplikasi

Urutan ini aman dan sebaiknya diikuti terutama saat pertama mencoba.

**Persiapan**
1. Pastikan **Bluetooth HP aktif**. Sebagian HP juga meminta **Lokasi (GPS)** aktif untuk memindai perangkat BLE.
2. Nyalakan daya ESP32 (lewat buck converter atau kabel USB).
3. Untuk uji pertama, **angkat robot** sehingga rodanya tidak menyentuh lantai.

**Menyambung**
4. Buka aplikasi, tekan **MULAI**.
5. Tekan **Pilih Perangkat**. Tunggu beberapa detik sampai muncul **LineFollower_WROOM**. Kalau daftar kosong, tutup lalu tekan lagi.
6. Pilih **LineFollower_WROOM**. Tulisan status berubah menjadi **Status : Terhubung**.

> Kamu **tidak perlu pairing** di pengaturan Bluetooth HP. Cukup pilih dari dalam aplikasi.

**Mengendalikan robot secara manual**
7. Tekan **ON** (relay akan berbunyi klik, motor mendapat daya).
8. Tekan **MANUAL**.
9. Tahan tombol **▲ ▼ ◄ ►** untuk menggerakkan robot, atau geser slider **Motor Kiri** dan **Motor Kanan** untuk mengatur tiap motor.
10. Tekan **■** atau lepas tombol untuk berhenti.

**Menjalankan mode otomatis**
7. Letakkan robot di atas garis, dengan sensor tengah tepat di garis.
8. Tekan **AUTO** (robot belum bergerak karena relay masih OFF).
9. Tekan **ON**. Robot langsung mengikuti garis.
10. Tekan **OFF** untuk menghentikan robot.

**Selesai**
11. Tekan **OFF**, lalu **Putus**, lalu matikan saklar utama robot.

---

## 7. Fungsi Setiap Bagian Aplikasi

### 7.1 Bagian koneksi dan status

| Bagian | Fungsi |
|---|---|
| **Pilih Perangkat** | Mencari perangkat BLE di sekitar dan memilih robot (nama `LineFollower_WROOM`). |
| **Putus** | Memutus sambungan Bluetooth antara HP dan robot. |
| **Status** | Menampilkan keadaan sambungan: `Terhubung` atau `Terputus`. |
| **Relay / Mode** | Dikirim robot setiap 0,3 detik. `Relay:ON` artinya motor mendapat daya. `Mode:AUTO` atau `Mode:MAN` menunjukkan mode yang sedang aktif. |
| **Sensor (Ki-Te-Ka)** | Kondisi 3 sensor garis secara berurutan: Kiri, Tengah, Kanan. Angka `1` artinya sensor itu sedang membaca garis, `0` artinya tidak. Contoh `010` berarti hanya sensor tengah yang di atas garis (robot sudah lurus). |

### 7.2 Tombol utama

| Tombol | Fungsi | Perintah |
|---|---|---|
| **ON** | Menyalakan relay sehingga motor mendapat daya. Robot baru bisa bergerak setelah ini ditekan. | `ON` |
| **OFF** | Mematikan relay dan menghentikan motor. Slider kembali ke 0. | `OFF` |
| **AUTO** | Mode otomatis: robot mengikuti garis sendiri memakai 3 sensor. | `MODE:A` |
| **MANUAL** | Mode manual: robot digerakkan dari HP. Slider kembali ke 0. | `MODE:M` |

### 7.3 Tombol arah (khusus mode MANUAL)

| Tombol | Gerakan robot | Perintah |
|---|---|---|
| ▲ Maju | Kedua motor maju | `F` |
| ▼ Mundur | Kedua motor mundur | `B` |
| ◄ Kiri | Berputar di tempat ke kiri (motor kiri mundur, kanan maju) | `LEFT` |
| ► Kanan | Berputar di tempat ke kanan (motor kiri maju, kanan mundur) | `RIGHT` |
| ■ Stop | Berhenti | `STOP` |

Tombol arah bekerja **selama ditahan**. Saat dilepas, robot berhenti. Kecepatannya mengikuti nilai slider **Kecepatan (V)**.

### 7.4 Slider Motor Kiri dan Motor Kanan

- **Fungsi:** mengatur **kecepatan sekaligus arah** setiap motor secara terpisah.
- **Rentang:** -255 sampai 255.
  - Angka **positif** berarti motor maju. Makin besar, makin cepat.
  - Angka **negatif** berarti motor mundur.
  - Angka **0** berarti motor berhenti.
- **Contoh pemakaian:**
  - Kiri `150`, kanan `150` : robot maju lurus.
  - Kiri `150`, kanan `80` : robot membelok ke kanan sambil maju.
  - Kiri `150`, kanan `-150` : robot berputar di tempat ke kanan.
- **Berlaku di:** mode **MANUAL** saja. Di mode AUTO, slider ini diabaikan.
- Slider ini **tidak memakai** nilai Kecepatan (V), karena nilainya langsung dikirim sebagai PWM.

### 7.5 Slider Kecepatan (V)

- **Fungsi:** menentukan **kecepatan dasar** robot.
- **Rentang:** 0 sampai 255.
- **Di mode AUTO:** ini adalah nilai acuan seluruh gerakan line follower.
  - Jalan lurus: kedua motor berputar sebesar V.
  - Belok halus: motor bagian dalam berputar sepertiga V.
  - Belok tajam: motor bagian dalam berputar mundur setengah V.
  - Jadi makin besar V, robot makin cepat **dan** makin agresif di tikungan. Kalau robot sering keluar dari garis, **turunkan V dulu**.
- **Di mode MANUAL:** dipakai oleh **tombol arah** (▲ ▼ ◄ ►). Slider Motor Kiri dan Kanan tidak terpengaruh.
- **Saran:** mulai dari 120 sampai 150. Motor gearbox kuning biasanya baru mulai berputar di sekitar 60 sampai 90. Kalau terlalu kecil, motor hanya berdengung dan tidak bergerak.
- Nilai V dibaca saat tombol arah **ditekan**. Kalau slider V digeser saat tombol sedang ditahan, kecepatan baru terpakai setelah tombol ditekan lagi.

### 7.6 Slider Kalibrasi Kiri (CL) dan Kalibrasi Kanan (CR)

- **Fungsi:** menyamakan kecepatan kedua motor.
- **Rentang:** 0 sampai 100 (persen).
- **Mengapa perlu?** Dua motor DC gearbox hampir tidak pernah sama persis. Walaupun diberi PWM yang sama, satu sisi biasanya berputar lebih cepat, sehingga robot **melengkung** padahal seharusnya lurus.
- **Cara kerja:** nilai PWM akhir motor dikalikan persentase kalibrasi.
  ```
  PWM akhir = PWM asli x kalibrasi / 100
  ```
  Contoh: PWM motor kiri 200 dengan Kalibrasi Kiri 80% menghasilkan PWM akhir 160.
- **Berlaku di:** **semua mode** (AUTO, tombol arah, dan slider manual). Kalibrasi selalu dihitung terakhir.
- **Catatan:** kalibrasi hanya bisa **mengurangi** kecepatan motor, tidak bisa menambah. Karena itu yang diturunkan adalah motor yang **lebih cepat**.

**Cara kalibrasi yang mudah:**
1. Atur Kalibrasi Kiri dan Kanan di **100%**, Kecepatan sekitar **150**.
2. Tekan **ON**, lalu **MANUAL**. Letakkan robot di lantai datar.
3. Tahan tombol **▲ Maju** dan lihat arah geraknya.
4. Kalau robot **melengkung ke kiri**, motor kanan terlalu cepat, jadi **turunkan Kalibrasi Kanan**. Kalau melengkung ke kanan, **turunkan Kalibrasi Kiri**.
5. Turunkan sedikit demi sedikit (3 sampai 5% setiap kali) sampai robot berjalan lurus.
6. Catat nilai yang pas. Nilai ini langsung berlaku juga di mode AUTO.

### 7.7 Ringkasan: pengaturan mana berlaku di mode mana

| Pengaturan | Mode AUTO | MANUAL (tombol arah) | MANUAL (slider motor) |
|---|---|---|---|
| Kecepatan (V) | Berlaku | Berlaku | Tidak berlaku |
| Kalibrasi Kiri (CL) | Berlaku | Berlaku | Berlaku |
| Kalibrasi Kanan (CR) | Berlaku | Berlaku | Berlaku |
| Slider Motor Kiri dan Kanan | Tidak berlaku | Tidak berlaku | Berlaku |
| Tombol arah | Tidak berlaku | Berlaku | Tidak berlaku |

> [!TIP]
> Saat memakai mode manual, pilih salah satu: tombol arah **atau** slider. Kalau keduanya dipakai bergantian, posisi slider di layar bisa berbeda dengan keadaan robot. Tekan **MANUAL** sekali untuk mengembalikan keduanya ke 0.

> [!NOTE]
> Nilai V, CL, dan CR **tidak tersimpan** di ESP32. Setelah robot dimatikan lalu dinyalakan lagi, nilainya kembali ke nilai awal di kode (V = 150, CL = 100, CR = 100), padahal posisi slider di aplikasi bisa jadi masih di nilai lama. Kalau sudah menemukan nilai kalibrasi yang pas, ubah nilai `baseSpeed`, `calL`, dan `calR` langsung di kode agar tidak perlu mengatur ulang setiap kali.

---

## 8. Cara Kerja Mode Auto dan Kalibrasi

Pada mode AUTO, ESP32 membaca 3 sensor terus-menerus lalu memilih gerakan berdasarkan polanya. Angka `1` artinya sensor di atas garis.

| Kiri | Tengah | Kanan | Keadaan | Gerakan robot |
|---|---|---|---|---|
| 0 | 1 | 0 | Garis tepat di tengah | Lurus |
| 1 | 1 | 0 | Garis agak ke kiri | Belok kiri halus |
| 1 | 0 | 0 | Garis jauh di kiri | Belok kiri tajam |
| 0 | 1 | 1 | Garis agak ke kanan | Belok kanan halus |
| 0 | 0 | 1 | Garis jauh di kanan | Belok kanan tajam |
| 1 | 1 | 1 | Persimpangan atau garis tebal | Lurus |
| 0 | 0 | 0 | Garis hilang | Berputar ke arah terakhir garis terlihat |

**Pengaman yang sudah ada di kode:**
- Relay dalam keadaan OFF saat ESP32 baru menyala.
- Kalau HP terputus, robot otomatis berhenti.
- Robot tidak akan bergerak selama relay belum di-ON-kan.

---

## 9. Daftar Perintah Bluetooth

Semua perintah berupa teks yang diakhiri baris baru (`\n`). Daftar ini berguna kalau kamu ingin mengetes lewat aplikasi lain atau mengembangkan aplikasinya.

| Perintah | Arti |
|---|---|
| `ON` | Relay ON (motor mendapat daya) |
| `OFF` | Relay OFF dan motor berhenti |
| `MODE:A` | Pindah ke mode otomatis |
| `MODE:M` | Pindah ke mode manual |
| `F` | Maju (kecepatan V) |
| `B` | Mundur (kecepatan V) |
| `LEFT` | Putar kiri di tempat (kecepatan V) |
| `RIGHT` | Putar kanan di tempat (kecepatan V) |
| `STOP` | Berhenti |
| `L:<angka>` | Motor kiri manual, -255 sampai 255 |
| `R:<angka>` | Motor kanan manual, -255 sampai 255 |
| `V:<angka>` | Kecepatan dasar, 0 sampai 255 |
| `CL:<angka>` | Kalibrasi kiri, 0 sampai 100 |
| `CR:<angka>` | Kalibrasi kanan, 0 sampai 100 |

**Status dari robot ke HP:** `ST:<relay>,<mode>,<kiri><tengah><kanan>`
Contoh: `ST:ON,AUTO,010`.

---

## 10. Mengatasi Masalah

| Masalah | Kemungkinan penyebab | Solusi |
|---|---|---|
| Upload gagal, muncul `Connecting......` terus | ESP32 belum masuk mode upload | Tahan tombol **BOOT** saat proses upload dimulai |
| Port tidak muncul di Arduino IDE | Driver belum terpasang atau kabel USB hanya untuk charger | Pasang driver CP2102 atau CH340, ganti kabel USB data |
| Error `Sketch too big` | Ukuran program BLE besar | Tools > Partition Scheme > **Huge APP** |
| Error kompilasi di bagian `getValue` | Versi board ESP32 terlalu lama | Perbarui board **esp32 by Espressif Systems** ke versi 3.x |
| Perangkat `LineFollower_WROOM` tidak muncul | Bluetooth atau lokasi HP mati, izin belum diberikan, atau ESP32 belum siap | Aktifkan Bluetooth dan lokasi, izinkan **Perangkat sekitar**, cek Serial Monitor muncul `BLE siap`, lalu tekan **Pilih Perangkat** lagi |
| Daftar perangkat kosong | Pemindaian belum selesai | Tunggu 3 sampai 5 detik, tutup daftar, buka lagi |
| Muncul izin ditolak atau aplikasi error saat memindai | Izin Bluetooth belum diberikan | Buka Pengaturan HP > Aplikasi > aplikasi ini > Izin, aktifkan **Perangkat sekitar** dan **Lokasi** |
| Status Terhubung, tapi tulisan Sensor tidak berubah | Blok `RegisterForStrings` belum ada atau UUID salah | Cek Kelompok 5 dan pastikan `TX_UUID` benar |
| Terhubung, tapi robot diam | Relay belum di-ON, baterai lemah, atau jumper ENA/ENB masih terpasang | Tekan **ON**, cek baterai, lepas jumper ENA dan ENB |
| Relay tidak berbunyi | Modul relay tidak stabil dengan sinyal 3,3 V atau VCC relay kurang daya | Pastikan VCC relay mendapat 5 V, atau pakai modul dengan optocoupler |
| Relay menyala terbalik (OFF malah menyala) | Jenis modul relay berbeda | Ubah `RELAY_ACTIVE_LOW` di kode |
| Robot menjauhi garis di mode AUTO | Logika sensor terbalik | Ubah `LINE_ON_HIGH` menjadi `false` |
| Robot berjalan melengkung | Dua motor tidak sama kuat | Lakukan kalibrasi (lihat bagian 7.6) |
| Maju malah mundur | Kabel motor terbalik | Tukar dua kabel motor di terminal L298N |
| Robot tidak bisa dihubungkan lagi setelah putus | Koneksi lama belum bersih | Tekan **Putus**, lalu pilih ulang perangkat. Kalau masih gagal, tekan **EN** di ESP32 |
| Motor hanya berdengung | PWM terlalu rendah | Naikkan **Kecepatan (V)** |
| ESP32 sering restart saat motor berputar | Noise dari motor atau baterai lemah | Pasang kapasitor 100 nF di terminal motor, cek baterai |
| Aplikasi tidak bisa dipasang | HP memblokir sumber tidak dikenal | Izinkan **Install dari sumber tidak dikenal** untuk file APK |

---

## 11. Catatan Keselamatan

- **Selalu uji dengan roda terangkat** sebelum menaruh robot di lantai.
- Jangan membalik kutub baterai. Pasang **saklar utama** dan sebaiknya **fuse** di jalur baterai.
- Pastikan semua **GND tersambung bersama**. Ini penyebab masalah yang paling sering terlewat.
- Jangan menyentuh L298N saat robot menyala lama karena modul ini bisa panas.
- Lepaskan baterai dari charger saat robot dipakai, dan jangan biarkan baterai lithium habis total.
- Jauhkan robot dari air.

---

<div align="center">

**by Ashar Hafid Nurqolby**
Laboratorium Teknik Fisika I
Teknik Fisika, Institut Teknologi Sumatera (ITERA)

*Tugas Besar Laboratorium Teknik Fisika I*

</div>
