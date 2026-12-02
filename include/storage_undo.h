#ifndef STORAGE_UNDO_H
#define STORAGE_UNDO_H

#include "models.h"

/*
 * storage_undo.h - Modul Infrastruktur: File Processing (Menu 11, 12, auto-load)
 *                  dan Stack Riwayat Undo (Menu 10).
 */

// =========================================================================
// 1. FILE PROCESSING
// =========================================================================
// Menentukan folder data: variabel lingkungan FARMCARE_DATA, atau otomatis
// "../test/" (dijalankan dari src/) atau "test/" (dijalankan dari root proyek).
void tentukanDirektoriData(void);

void muatData(void);
void muatTanaman(void);
void muatPanen(void);
void muatTransaksi(void);
void muatBiaya(void);
void muatRiwayat(void);
void muatDistribusi(void);

int simpanTanaman(void);        // semua simpanXxx(): 1 jika berhasil, 0 jika gagal
int simpanPanen(void);
int simpanTransaksi(void);
int simpanBiaya(void);
int simpanRiwayat(void);
int simpanDistribusi(void);

int simpanData(void);           // 1 jika SEMUA file berhasil disimpan
void bebaskanSemua(void);

// =========================================================================
// 2. STACK RIWAYAT TINDAKAN (LIFO) UNTUK UNDO
// =========================================================================
// jenis      : tipe tindakan (lihat TipeAksi di models.h)
// id_target  : ID data yang dikenai tindakan (id tanaman / panen / transaksi / distribusi)
// nilai_lama : snapshot yang dibutuhkan undo (mis. harga lama)
void pushRiwayat(TipeAksi jenis, int id_target, float nilai_lama, const char *deskripsi);
int  popRiwayat(NodeRiwayat *hasil);     // 1 jika ada yang di-pop (disalin ke *hasil), 0 jika kosong
int  riwayatKosong(void);
void freeRiwayatStack(void);

void tampilkanRiwayatAksi(void);
void undoAksiTerakhir(void);
void menuRiwayat(void);                  // Menu 10

#endif
