#!/bin/sh
# Pengujian otomatis FarmCare. Jalankan dari mana saja:  sh test/jalankan_tes.sh
# Data uji dibaca dari test/contoh_data lalu disalin ke folder sementara,
# sehingga file data asli tidak tersentuh (lewat variabel FARMCARE_DATA).
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT" || exit 1
gcc -Wall -Wextra -g -o farmcare src/*.c || { echo "GAGAL KOMPILASI"; exit 1; }

GAGAL=0
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

siapkan() { rm -rf "$TMP/data"; mkdir -p "$TMP/data"; cp test/contoh_data/*.txt "$TMP/data/"; }
jalankan() { FARMCARE_DATA="$TMP/data" ./farmcare < "test/skenario/$1" > "$TMP/$2.out" 2>&1; echo $? > "$TMP/$2.code"; }
cek() {   # cek <berkas-keluaran> <teks-yang-harus-ada> <nama-uji>
    if grep -qF -- "$2" "$TMP/$1.out"; then echo "  [PASS] $3"; else echo "  [FAIL] $3  (tidak ditemukan: $2)"; GAGAL=$((GAGAL+1)); fi
}

echo "A. Contoh pada dokumen proyek (panen, biaya, penjualan, F10, F13, F14)"
siapkan; jalankan A_contoh_dokumen.in A
cek A "Stok Tomat saat ini: 500.00 kg"                "F04/F05 stok bertambah setelah panen"
cek A "TRANSAKSI DITOLAK (diminta 999.00"             "F10 penjualan melebihi stok ditolak"
cek A "Stok sesudah     : 300.00 kg"                  "F13 stok 500 -> 300"
cek A "Seluruh jumlah pada transaksi ini sudah dicatat" "F13 stok tidak terpotong dua kali"
cek A "Biaya Dialokasikan   : Rp 300000"              "alokasi biaya proporsional (200/500 x 750000)"
cek A "Estimasi Keuntungan  : Rp 850000"              "F14 estimasi keuntungan Rp850.000"
cek A "Status               : Untung"                 "klasifikasi untung/impas/rugi"

echo "B. Simpan lalu muat ulang (F15)  [memakai data hasil skenario A]"
jalankan B_muat_ulang.in B
cek B "Total Stok Tersedia    : 300.00 kg"            "stok tersimpan & dimuat ulang"
cek B "Estimasi Keuntungan    : Rp 850000"            "transaksi/biaya tersimpan & dimuat ulang"

echo "C. Validasi relasi (F03)"
siapkan; jalankan C_validasi_relasi.in C
cek C "TIDAK DAPAT dihapus karena masih dipakai"      "hapus tanaman yang punya panen ditolak"
cek C "ID tidak dapat diubah karena sudah dipakai"    "ubah ID tanaman yang punya relasi ditolak"

echo "D. Stack Undo (LIFO)"
siapkan; jalankan D_undo.in D
cek D "Berhasil: panen dibatalkan"                    "undo panen (aksi terakhir)"
cek D "harga jual Cabai dikembalikan menjadi Rp 40.000" "undo ubah harga"
cek D "Berhasil: data tanaman dihapus kembali"        "undo tambah tanaman"
cek D "Tidak ada tindakan yang dapat dibatalkan"      "stack kosong ditangani"

echo "E. Input rusak & EOF (tidak boleh hang / crash)"
siapkan; jalankan E_input_rusak_eof.in E
cek E "Input harus berupa angka"                      "huruf pada menu ditolak"
cek E "Terima kasih telah menggunakan aplikasi FarmCare" "keluar normal saat EOF"
if [ "$(cat "$TMP/E.code")" != "0" ]; then echo "  [FAIL] kode keluar EOF != 0"; GAGAL=$((GAGAL+1)); else echo "  [PASS] kode keluar 0"; fi

echo
if [ "$GAGAL" -eq 0 ]; then echo "SEMUA UJI LULUS"; exit 0; else echo "$GAGAL UJI GAGAL"; exit 1; fi
