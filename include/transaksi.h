#ifndef TRANSAKSI_H
#define TRANSAKSI_H

#include <stdio.h>
#include "models.h"

/*
 * transaksi.h - Modul Biaya Produksi (MENU 5), Harga Jual (MENU 6),
 *               Penjualan (MENU 7), dan Distribusi (MENU 8).
 *
 * Struktur data (sesuai models.h): doubly linked list dengan pointer head & tail
 *   Penjualan  : headPenjualan,  tailPenjualan
 *   Biaya      : headBiaya,      tailBiaya
 *   Distribusi : headDistribusi, tailDistribusi
 * Inisialisasi (= NULL) keenam pointer tersebut diletakkan satu kali di main.c.
 *
 * Kebutuhan dari tanaman.h: cariTanamanById(), catatPerubahanStok(), hashTableTanaman, TABLE_SIZE_TANAMAN
 */

// Penghitung ID otomatis (pola sama dengan id_panen_terakhir di tanaman.c)
extern int id_transaksi_terakhir;
extern int id_biaya_terakhir;
extern int id_distribusi_terakhir;

// =========================================================================
// 1. OPERASI DASAR TRANSAKSI PENJUALAN
// =========================================================================
void           insertTransaksiNode(TransaksiPenjualan data);      // dipanggil muatTransaksi()
NodePenjualan *cariTransaksiById(int id_transaksi);
void           hapusTransaksiById(int id_transaksi);
void           simpanKeFileTransaksi(FILE *fp);                   // dipanggil simpanTransaksi()
void           freeHashTableTransaksi(void);                      // dipanggil bebaskanSemua()

// =========================================================================
// 2. OPERASI DASAR BIAYA PRODUKSI
// =========================================================================
void           insertBiayaNode(BiayaProduksi data);               // dipanggil muatBiaya()
NodeBiaya     *cariBiayaById(int id_biaya);
void           hapusBiayaById(int id_biaya);
void           simpanKeFileBiaya(FILE *fp);                       // dipanggil simpanBiaya()
void           freeHashTableBiaya(void);                          // dipanggil bebaskanSemua()

// =========================================================================
// 3. OPERASI DASAR DISTRIBUSI
// =========================================================================
void            insertDistribusiNode(Distribusi data);            // dipanggil muatDistribusi()
NodeDistribusi *cariDistribusiById(int id_distribusi);
void            hapusDistribusiById(int id_distribusi);
void            simpanKeFileDistribusi(FILE *fp);                 // dipanggil simpanDistribusi()
void            freeHashTableDistribusi(void);                    // dipanggil bebaskanSemua()

// =========================================================================
// 4. FUNGSI PERHITUNGAN (dipakai juga oleh laporan.c untuk F07, F11, F14)
// =========================================================================
double hitungTotalBiayaProduksi(int id_tanaman);                  // F07: jumlah seluruh nominal_rupiah
float  hitungNilaiPenjualan(float jumlah, float harga_satuan);    // F11
double hitungTotalBiayaDistribusi(int id_tanaman);                // biaya distribusi per tanaman
float  hitungJumlahTerdistribusi(int id_transaksi);               // jumlah yang sudah dikirim

// =========================================================================
// 5. PEMBATALAN (mengembalikan stok; dipanggil oleh Undo di storage_undo.c)
// =========================================================================
int batalkanPenjualanById(int id_transaksi);        // 1 jika berhasil
int batalkanDistribusiById(int id_distribusi);      // 1 jika berhasil

// =========================================================================
// 6. FITUR & MENU
// =========================================================================
// MENU 5 - Biaya Produksi
void tambahBiayaProduksi(void);
void tampilkanRincianBiaya(void);
void tampilkanTotalBiaya(void);
void menu5BiayaProduksi(void);

// MENU 6 - Harga Jual
void tampilkanDaftarHarga(void);
void aturHargaJual(void);
void menu6HargaJual(void);

// MENU 7 - Penjualan
void catatPenjualan(void);
void tampilkanDaftarPenjualan(void);
void hitungNilaiPenjualanMenu(void);
void menu7Penjualan(void);

// MENU 8 - Distribusi
void catatDistribusi(void);
void tampilkanDaftarDistribusi(void);
void ubahStatusDistribusi(void);
void hitungBiayaDistribusi(void);
void menu8Distribusi(void);

#endif