#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

/*
 * utils.h - Fungsi bantu input & format yang dipakai SEMUA modul.
 * (Sebelumnya fungsi-fungsi ini bersifat static di transaksi.c sehingga
 *  tanaman.c / laporan.c / main.c tidak bisa memakainya dan masing-masing
 *  menulis scanf() yang tidak divalidasi.)
 *
 * Semua fungsi input membaca SATU BARIS (fgets) sehingga tidak ada sisa
 * newline di buffer, dan aman terhadap EOF (tidak ada infinite loop).
 */

// Mengubah angka menjadi teks "Rp 1.200.000" (8 buffer bergilir)
const char *teksRupiah(double nilai);

// Membaca satu baris. Return: 1 berhasil, 0 jika EOF
int bacaBarisInput(const char *prompt, char *buf, size_t ukuran);

// Return: 1 valid, 0 tidak valid, -1 input berakhir (EOF)
int inputAngkaBulat(const char *prompt, int *hasil);
int inputAngkaDesimal(const char *prompt, float *hasil);

// Membaca teks; karakter '|' diganti '/' agar format file tidak rusak.
// Return: 1 jika terisi, 0 jika kosong/EOF
int inputTeks(const char *prompt, char *buf, size_t ukuran);

// Validasi format DD-MM-YYYY + kalender (termasuk tahun kabisat)
int tanggalValid(const char *tanggal);
int inputTanggal(const char *prompt, char *out);   // out minimal 11 byte

// Konfirmasi y/n. Return: 1 jika y/Y, 0 selain itu
int inputKonfirmasi(const char *prompt);

#endif
