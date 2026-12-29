# MALZ Hollow Purple

Efek energi untuk video vertikal. Nyalakan biru di jari pertama dan merah di jari kedua. Saat jari menyatu, bola ungu terbentuk, meluncur ke tangan lawan, lalu dilempar balik hingga meledak di depan kamera.

![Tiga frame demo dari renderer, dari dua bola energi hingga ledakan ungu](docs/plasma.jpg)

**[Coba demo](#coba-demo) · [Edit video sendiri](#edit-video-sendiri) · [Ritme gerakan](#ritme-gerakan) · [Pengaturan](#pengaturan)**

Renderer C++ menggambar plasma, petir, percikan, pantulan, gelombang kejut, asap dan serpihan. Python menyusun efek suara stereo dan mengatur FFmpeg. Setelah instalasi, seluruh proses berjalan lokal di CPU tanpa GPU khusus atau kunci API.

> **Posisi jari ditandai manual.** Preset bawaan mengikuti satu koreografi. Untuk rekaman lain, gunakan editor titik. Demo dan hasilnya mengandung kilatan terang serta suara ledakan.

## English quick start

Create a vertical plasma effect with a local C++ renderer, Python and FFmpeg. The [offline editor](editor.html) lets you place keyframes by hand. The built-in demo needs no camera footage. It contains bright flashes and loud sound effects.

[Download the source ZIP](https://github.com/malzofficially-png/malz-hollow-purple/archive/refs/heads/main.zip), or follow the Git commands below on Ubuntu or Debian. After setup, run `python render.py --demo -o output/demo.mp4`. To preview one frame without audio, use the `--still` example below.

## Coba demo

Gunakan Ubuntu 24.04 atau Debian dengan Python 3.10+, FFmpeg dengan libx264, dan g++ dengan OpenMP. Di Windows, jalankan perintah Linux ini dari Ubuntu di WSL.

```bash
sudo apt update
sudo apt install -y git g++ ffmpeg python3 python3-venv
git clone https://github.com/malzofficially-png/malz-hollow-purple.git
cd malz-hollow-purple
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
python render.py --demo -o output/demo.mp4
```

Buka **`output/demo.mp4`** untuk menonton semua efek di latar gelap. Jika membuka terminal baru, masuk ke folder proyek dan aktifkan kembali `source .venv/bin/activate`.

Ingin cek satu frame saja?

```bash
python render.py --demo --still 148 -o output/dua-warna.png
```

## Edit video sendiri

1. Rekam video vertikal 9∶16 sekitar 10,1 detik. Ikuti tabel gerakan di bawah. Untuk hasil terbaik gunakan MP4 H.264 pada 30 fps.
2. Buka **`editor.html`** dari folder hasil unduhan di browser. Tekan **Buka video** dan pilih klip lokal. Editor menampilkan penanda posisi. Efek lengkap muncul saat render.
3. Mulai dengan jalur kosong untuk rekaman baru. Untuk mengoreksi preset, pilih **Impor JSON** dan buka [presets/default.json](presets/default.json). Pilih **Biru**, **Merah**, atau **Ungu**.
4. Geser slider atau tekan tombol panah. Ketuk ujung jari untuk biru dan merah. Saat ungu, ketuk **pusat bola** yang ingin ditampilkan. Ikuti tangan saat menangkap, lalu geser pusat bola ke tengah layar saat dilempar balik.
5. Tandai awal, akhir dan perubahan arah setiap gerakan. Tambah titik tiap 1–3 frame saat tangan bergerak cepat. Penanda putus-putus menunjukkan perkiraan posisi. Klik ulang untuk mengoreksi, atau tekan **Urungkan**.
6. Tekan **Simpan tracks.json**. Letakkan file ini di folder proyek. Simpan rekaman di `private/klip.mp4` atau sesuaikan jalurnya dalam perintah berikut.

```bash
# Periksa posisi warna dan tangkapan
python render.py private/klip.mp4 --tracks tracks.json --still 148 -o output/jari.png
python render.py private/klip.mp4 --tracks tracks.json --still 242 -o output/tangkap.png

# Cek gerakan, lalu ekspor hasil akhir
python render.py private/klip.mp4 --tracks tracks.json -o output/draft.mp4
python render.py private/klip.mp4 --tracks tracks.json --mode full -o output/final.mp4
python render.py private/klip.mp4 --tracks tracks.json --mode mobile -o output/hp.mp4
```

Untuk memakai koordinat preset langsung, hilangkan `--tracks tracks.json`. Editor hanya menyimpan koordinat. Gunakan nilai awal klip yang sama di editor dan pada opsi `--start`. Browser dapat menampilkan pergeseran kecil pada video dengan frame rate variabel. Periksa hasil dengan `--still`.

## Ritme gerakan

Nomor frame dimulai dari nol. Waktu di kolom kiri mengacu pada klip sumber sesudah `--start`.

| Detik sumber | Frame editor | Gerakan |
| --- | --- | --- |
| 0–3,27 | 0–98 | Siapkan posisi kamera dan tangan |
| 3,30–4,50 | 99–135 | Angkat jari pertama untuk biru |
| 4,53–5,43 | 136–163 | Buka jari kedua untuk merah |
| 5,47–5,53 | 164–166 | Rapatkan jari sampai bola menyatu |
| 5,57–7,20 | 167–216 | Tahan bola ungu lalu tarik tangan |
| 7,23–7,47 | 217–224 | Lepaskan bola ke arah tangan lawan |
| 7,50–7,93 | 225–238 | Tangkap dan genggam |
| 7,97–8,67 | 239–260 | Buka telapak dan lempar balik |
| 8,70–10,03 | 261–301 | Ledakan dan sisa asap |

Render memakai **302 frame sumber**, memperlambat bagian tangkapan, lalu menghasilkan **320 frame pada 30 fps** atau sekitar **10,67 detik**. Klip panjang dipotong dan klip pendek menahan frame terakhir. Video yang berbeda rasio dipotong dari tengah.

Editor memakai frame **sumber**. Opsi `--still` memakai frame **hasil**. Sampai frame 221, nomornya sama. Untuk sumber 222–239, gunakan `222 + 2 × (frame − 222)`. Mulai sumber 240, tambahkan 18. Contohnya, frame sumber 232 tampil di frame hasil 242.

## Pengaturan

| Opsi | Fungsi |
| --- | --- |
| `--mode draft` | 540 × 960, mode awal untuk cek gerakan |
| `--mode mobile` | 720 × 1280, diperkecil dari render Full HD |
| `--mode full` | 1080 × 1920, detail tertinggi |
| `--start 2.5` | Mulai dari detik 2,5 di video sumber |
| `--jobs 2` | Batasi thread render untuk perangkat dengan RAM terbatas |
| `--original 0` | Hilangkan suara rekaman dan pertahankan efek suara |
| `--sfx 0.6` | Kecilkan efek suara. Nilai kedua kontrol audio berkisar 0–2 |
| `--still 288` | Ekspor satu frame PNG untuk melihat ledakan |

Jalankan `python render.py --help` untuk melihat semua opsi. Video tanpa audio tetap dapat diproses. Gunakan nama output baru untuk setiap percobaan.

## Format titik dan kode

Setiap titik berisi `[frame, x, y]` di bidang 540 × 960, dengan titik nol di kiri atas. Susun frame secara menaik tanpa duplikat. Renderer menghitung posisi di antara dua titik secara linear. Di luar titik pertama dan terakhir, posisi terdekat dipertahankan selama warna tersebut aktif.

Contoh minimal untuk menguji tiga jalur dengan latar demo

```json
{
  "blue": [[99, 340, 435], [165, 275, 410]],
  "red": [[136, 180, 430], [165, 265, 410]],
  "purple": [[164, 270, 375], [216, 270, 545], [225, 350, 320], [239, 310, 375], [261, 270, 475]]
}
```

Simpan sebagai `tracks.json` dan jalankan `python render.py --demo --tracks tracks.json -o output/custom.mp4`.

| File | Bagian yang diatur |
| --- | --- |
| [render.py](render.py) | Validasi, persiapan klip, kompilasi, encoding dan pemeriksaan jumlah frame |
| [editor.html](editor.html) | Penanda lokal, impor dan ekspor JSON |
| [src/track.h](src/track.h) | Waktu gerak lambat dan radius bola |
| [src/vfx.cpp](src/vfx.cpp) | Warna, petir, pantulan, partikel, kamera dan cahaya |
| [src/shards.h](src/shards.h) | Serpihan saat ledakan |
| [src/soundfx.py](src/soundfx.py) | Sintesis efek suara dan pencampuran dengan suara rekaman |

Untuk mengubah waktu aksi, sesuaikan juga efek visual dan suara. JSON hanya mengatur posisi. Efek genggaman memperkirakan bagian tangan dari warna piksel, sehingga pencahayaan dapat memengaruhi hasilnya.

## Pemecahan masalah

- **Ruang disk kurang** — Sisakan sekitar 1 GB untuk draft atau 3 GB untuk mobile dan full. Lokasi kerja sementara mengikuti `TMPDIR`.
- **Editor tidak memutar video** — Konversi dulu dengan `ffmpeg -i input.mov -vf fps=30 -c:v libx264 -pix_fmt yuv420p -c:a aac klip.mp4`. Pakai klip hasil konversi di editor dan renderer.
- **Titik tidak pas** — Cek waktu mulai dan jalur warna. Tambah titik di tempat tangan berbelok. Untuk video baru, mulai dengan jalur kosong agar koordinat lama tidak ikut terbaca.
- **Render berhenti karena RAM** — Gunakan `--mode draft --jobs 1` dan periksa beberapa frame terlebih dahulu.

## Pengujian

```bash
python -m unittest discover -s tests -v
# Opsional, gunakan Node.js 18+ untuk tes logika editor
node tests/editor.test.cjs
```

Semua contoh gambar dibuat dari mode demo. Rekaman dan suara pribadi tidak disertakan. Simpan media kerja di folder `private/` agar Git mengabaikannya.

---

[MALZ OFFICIAL](https://github.com/malzofficially-png) · [Laporkan masalah](https://github.com/malzofficially-png/malz-hollow-purple/issues) · [Proyek lain](https://github.com/malzofficially-png?tab=repositories)
