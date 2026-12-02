# FarmCare (EcoCare) — Sistem Pengelolaan Hasil Panen dan Distribusi Pertanian

Konsep Pemrograman Kelas A · Project Based Learning · Kelompok 2
Program Studi Informatika, Fakultas Teknologi Informasi dan Sains Data, Universitas Sebelas Maret

FarmCare adalah aplikasi konsol berbahasa C untuk mencatat data tanaman, hasil panen, persediaan, biaya produksi, harga jual, penjualan, dan distribusi, lalu menampilkan laporan serta estimasi keuntungan. Data disimpan di file teks sehingga tetap ada setelah program ditutup.

## Anggota Kelompok

| Anggota | NIM | Peran | Tanggung jawab |
|---|---|---|---|
| Alifah | 21114012610009 | Lead dan Infrastruktur Data | `models.h`, `main.c`, `storage_undo.h/.c` (Menu 10–12, auto-load) |
| Farrel Daniel Abimanyu | 21114012610049 | Modul Hulu | `tanaman.h/.c` (Menu 2, 3, 4) |
| Ananda Alifa Putra Permana | 21114012610013 | Modul Hilir | `transaksi.h/.c` (Menu 5, 6, 7, 8) |
| Muhammad Raif Elwansyah | 21114012610105 | Modul Analitik | `laporan.h/.c` (Menu 1 dan 9) |

## Fitur

| Menu | Nama | Fungsi |
|---|---|---|
| 1 | Dashboard | Ringkasan tanaman, panen, stok, pendapatan, dan keuntungan |
| 2 | Kelola Data Tanaman | Tampil, tambah, ubah, hapus, cari (dengan validasi relasi) |
| 3 | Pencatatan Hasil Panen | Catat panen (stok bertambah otomatis), riwayat, rekapitulasi |
| 4 | Pengelolaan Persediaan | Lihat dan cari stok, stok minimum, riwayat perubahan stok |
| 5 | Biaya Produksi | Input biaya (bibit, pupuk, tenaga kerja, lainnya) dan total biaya |
| 6 | Harga Jual | Tampilkan dan atur harga jual |
| 7 | Penjualan | Catat transaksi, tolak jika melebihi stok, hitung nilai penjualan |
| 8 | Distribusi | Catat pengiriman, ubah status, hitung biaya distribusi |
| 9 | Laporan dan Keuntungan | Laporan panen, stok, penjualan, distribusi, keuntungan, rekap 12 bulan |
| 10 | Riwayat / Undo | Lihat riwayat dan batalkan tindakan terakhir |
| 11 | Simpan Data | Simpan semua data ke file |
| 12 | Keluar | Simpan otomatis lalu keluar |

## Struktur Folder

```
.
├── src/        # source code (.c)
│   ├── main.c            # titik masuk dan loop menu
│   ├── tanaman.c         # Menu 2, 3, 4
│   ├── transaksi.c       # Menu 5, 6, 7, 8
│   ├── laporan.c         # Menu 1 dan 9
│   ├── storage_undo.c    # file processing dan stack Undo (Menu 10, 11, 12)
│   └── utils.c           # input aman, validasi tanggal, format Rupiah
├── include/    # header (.h): models.h, tanaman.h, transaksi.h, laporan.h, storage_undo.h, utils.h
├── test/       # data uji
│   ├── contoh_data/      # data awal untuk pengujian
│   ├── skenario/         # skenario input A–E
│   └── jalankan_tes.sh   # pengujian otomatis
├── doc/        # dokumentasi program dan README
├── Makefile
└── README.md
```

## Persyaratan

- Kompilator C (GCC) di Windows (MinGW atau Git Bash), Linux, atau macOS.
- Opsional: `make` dan `sh` untuk Makefile dan pengujian otomatis.
- Tidak ada library pihak ketiga; hanya `stdio.h`, `stdlib.h`, `string.h`, `ctype.h`.

## Cara Kompilasi dan Menjalankan

Dari folder utama proyek:

```bash
# Kompilasi
gcc -Wall -Wextra -o farmcare src/*.c      # atau: make

# Menjalankan
./farmcare                                  # Windows: farmcare.exe  (atau: make run)
```

Program dapat dijalankan dari folder utama maupun dari `src/`. Folder data dipilih otomatis (`test/` atau `../test/`) dan dapat diganti dengan variabel lingkungan `FARMCARE_DATA`:

```bash
FARMCARE_DATA=/path/ke/folder/data ./farmcare
```

## Contoh Alur Penggunaan

1. Menu 2: tambah tanaman (mis. Tomat, kg).
2. Menu 3: catat hasil panen, stok bertambah otomatis.
3. Menu 5: input biaya produksi.
4. Menu 6: atur harga jual.
5. Menu 7: catat penjualan (jumlah melebihi stok akan ditolak).
6. Menu 8: catat distribusi atas transaksi tersebut (stok tidak terpotong dua kali).
7. Menu 9 → Laporan Keuntungan: lihat estimasi keuntungan dan statusnya.
8. Menu 12: keluar; data tersimpan otomatis dan dimuat lagi saat program dijalankan berikutnya.

## Format Data

Enam file teks di folder data dengan pemisah `|` dan baris pertama sebagai header: `tanaman.txt`, `panen.txt`, `biaya.txt`, `penjualan.txt`, `distribusi.txt`, `riwayat_stok.txt`. Karakter `|` pada input teks otomatis diganti `/`. Tanggal berformat `DD-MM-YYYY`.

## Aturan Perhitungan

- Nilai penjualan = jumlah × harga satuan saat transaksi.
- Stok akhir = stok awal + panen − terjual − dikirim langsung. Penjualan mengurangi stok sekali; distribusi atas transaksi (`ID transaksi > 0`) tidak mengurangi stok lagi.
- Biaya teralokasi = total biaya produksi × (total terjual ÷ total panen), rasio maksimum 100%.
- Estimasi keuntungan = pendapatan − biaya teralokasi − biaya distribusi; persentase = keuntungan ÷ pendapatan × 100.
- Keuntungan adalah estimasi pembelajaran, bukan laporan akuntansi atau pajak.

## Undo

Mendukung pembatalan: tambah tanaman, ubah harga jual, tambah panen, penjualan (stok dikembalikan), dan distribusi. Stack hanya berlaku selama sesi berjalan. Undo ditolak jika membuat stok negatif.

## Pengujian

```bash
sh test/jalankan_tes.sh        # atau: make test
```

Skrip menjalankan 5 skenario pada salinan data sementara (data asli tidak berubah):

| Skenario | Yang diuji |
|---|---|
| A | Contoh dokumen: stok 500 menjadi 300, penjualan berlebih ditolak, keuntungan Rp850.000 |
| B | Simpan lalu muat ulang data |
| C | Validasi relasi (hapus/ubah ID tanaman yang dipakai ditolak) |
| D | Undo (stack LIFO) dan stack kosong |
| E | Input rusak dan EOF tidak membuat program berhenti |

## Konsep C yang Diterapkan

Kondisional, perulangan, array, function, pointer, struct, union (dengan enum penanda), doubly linked list, hash table, stack, dan file processing.
