# FarmCare — Dokumentasi Program

Konsep Pemrograman Kelas A · Project Based Learning · Bahasa C

## 1. Cara kompilasi & menjalankan
```
gcc -Wall -Wextra -o farmcare src/*.c      # Linux/macOS/MinGW/Git Bash (atau: make)
./farmcare                                  # Windows: farmcare.exe
```
Tidak ada library pihak ketiga; hanya pustaka standar C (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h`).
Folder data dipilih otomatis: `../test/` bila dijalankan dari `src/`, `test/` bila dari root proyek.
Dapat ditimpa dengan variabel lingkungan `FARMCARE_DATA` (dipakai oleh skrip pengujian).

## 2. Struktur folder
| Folder / file | Isi |
|---|---|
| `src/main.c` | titik masuk, loop menu utama (Menu 1 & 12), definisi variabel global list |
| `src/tanaman.c` | Menu 2, 3, 4: tanaman, hasil panen, persediaan (hash table + doubly linked list) |
| `src/transaksi.c` | Menu 5, 6, 7, 8: biaya produksi (union), harga jual, penjualan, distribusi |
| `src/laporan.c` | Menu 1 & 9: dashboard, laporan, estimasi keuntungan, rekap bulanan |
| `src/storage_undo.c` | Menu 10, 11, 12: file processing & stack riwayat/undo |
| `src/utils.c` | input aman (baris demi baris, bebas `scanf`), validasi tanggal, format Rupiah |
| `include/*.h` | deklarasi; `models.h` memuat seluruh struct, union, enum, node |
| `test/` | file data + `contoh_data/` (data uji), `skenario/` (input uji), `jalankan_tes.sh` |

## 3. Pemetaan persyaratan
| Kode | Fungsi utama | Lokasi |
|---|---|---|
| F01–F03 | `tambahDataTanaman`, `tampilkanDaftarTanaman`, `ubahDataTanaman`, `hapusDataTanaman` (validasi relasi: `tanamanMemilikiRelasi`) | tanaman.c |
| F04–F05 | `tambahHasilPanen` (stok otomatis bertambah), `tampilkanStok` | tanaman.c |
| F06–F07 | `tambahBiayaProduksi`, `tampilkanRincianBiaya`, `hitungTotalBiayaProduksi` | transaksi.c |
| F08 | `aturHargaJual`, `tampilkanDaftarHarga` | transaksi.c |
| F09–F11 | `catatPenjualan` (validasi stok, nilai = jumlah × harga) | transaksi.c |
| F12–F13 | `catatDistribusi`, `ubahStatusDistribusi`; stok hanya berkurang SEKALI | transaksi.c |
| F14 | `hitungLabaEstimasi` (klasifikasi untung/impas/rugi, persentase) | laporan.c |
| F15 | laporan (`tampilkanLaporan`), `simpanData`, `muatData` | laporan.c, storage_undo.c |

| Konsep C | Bukti dalam kode |
|---|---|
| Kondisional | `switch` menu, validasi stok (F10), klasifikasi untung/impas/rugi |
| Perulangan | `do-while` menu, `for` penelusuran hash table, `while` linked list |
| Array | `perJenis[4]` (biaya per jenis), `panen_per_bulan[12]`, `penjualan_per_bulan[12]` (indeks = bulan − 1), `hashTable*[]` |
| Function | puluhan function di luar `main()` |
| Pointer | `tanamanMemilikiRelasi(..., int *panen, ...)`, `hitungLabaEstimasi(..., double *pendapatan, ...)`, `NodeTanaman* cariTanamanById()`, pointer fungsi pada `simpanKeFileData` |
| Struct | `Tanaman`, `DataPanen`, `TransaksiPenjualan`, `Distribusi`, `BiayaProduksi` |
| Union | `NilaiBiaya` + tag enum `JenisBiaya`; hanya anggota aktif yang dibaca/ditulis |
| Linked list | doubly linked list (`NodeTanaman/Panen` di bucket hash; `NodeBiaya/Penjualan/Distribusi` dengan head & tail), `malloc`/`free` berpasangan |
| Stack | `NodeRiwayat`, `pushRiwayat`, `popRiwayat` (LIFO), `undoAksiTerakhir` |
| File processing | `fopen`/`fprintf`/`fgets`+`sscanf`/`fclose`, file hilang ditangani, kegagalan tulis dilaporkan |

**Alasan union:** satu catatan biaya hanya berisi SATU jenis kuantitas yang saling eksklusif (bibit/pupuk = jumlah barang, tenaga kerja = jumlah hari kerja, lainnya = nominal Rp). Union menghemat memori dan menegaskan eksklusivitas; tag `jenis` menentukan anggota yang valid.

## 4. Aturan perhitungan & asumsi
* Nilai penjualan = jumlah × harga satuan **yang berlaku saat transaksi** (disimpan di transaksi).
* Stok akhir = stok awal + panen − terjual/dikirim langsung. Penjualan mengurangi stok sekali; distribusi atas transaksi
  (`ID transaksi > 0`) **tidak** mengurangi stok lagi; hanya pengiriman langsung (`ID transaksi = 0`) yang memotong stok.
* **Alokasi biaya produksi** (proporsional): biaya alokasi = total biaya produksi tanaman × (total terjual ÷ total panen tanaman),
  dengan rasio dibatasi maksimum 100%. Setiap biaya hanya dihitung satu kali.
* Keuntungan estimasi = pendapatan − biaya alokasi − biaya distribusi. Persentase = keuntungan ÷ pendapatan × 100 (bila pendapatan > 0).
* Pengiriman langsung (tanpa penjualan) hanya menambah biaya distribusi dan mengurangi stok; tidak dihitung sebagai penjualan.
* Keuntungan adalah estimasi pembelajaran, bukan laporan akuntansi/pajak.

## 5. Format file data (pemisah `|`, baris pertama = header)
`tanaman.txt`, `panen.txt`, `biaya.txt`, `penjualan.txt`, `distribusi.txt`, `riwayat_stok.txt`. Karakter `|` pada input teks otomatis diganti `/`.

## 6. Undo
Mendukung: tambah tanaman, ubah harga jual, tambah panen, penjualan (stok dikembalikan, distribusi terkait ikut dibatalkan), distribusi.
Stack hanya berlaku selama sesi berjalan (tidak disimpan ke file). Undo yang mustahil (mis. stok sudah di bawah jumlah panen) ditolak agar stok tidak negatif.

## 7. Pengujian
`sh test/jalankan_tes.sh` — 5 skenario: contoh dokumen (laba Rp850.000, stok 300), simpan/muat ulang, validasi relasi, undo, input rusak/EOF.
