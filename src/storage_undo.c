#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/models.h"
#include "../include/storage_undo.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"

// Function untuk mengkoneksikan data dari File
void muatTanaman(void) {
    FILE *fp = fopen("../test/tanaman.txt", "r");
    if (fp == NULL) {
        printf("[Info] File tanaman.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    Tanaman temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%49[^|]|%29[^|]|%14[^|]|%f|%f",
                   &temp.id, temp.nama, temp.kategori,
                   temp.satuan, &temp.harga_jual, &temp.stok) == 6) {
            insertTanamanNode(temp);
        }
    }

    fclose(fp);
}

void muatPanen(void) {
    FILE *fp = fopen("../test/panen.txt", "r");
    if (fp == NULL) {
        printf("[Info] File panen.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    DataPanen temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%d|%10[^|]|%f|%19[^|]|%49[^\n]",
                   &temp.id_panen, &temp.id_tanaman, temp.tanggal, &temp.jumlah_panen, temp.kualitas, temp.lokasi) == 6) {
            insertPanenNode(temp);
        }
    }

    fclose(fp);
}

void muatTransaksi(void) {
    FILE *fp = fopen("../test/penjualan.txt", "r");
    if (fp == NULL) {
        printf("[Info] File penjualan.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    TransaksiPenjualan temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%d|%49[^|]|%10[^|]|%f|%f|%f",
                   &temp.id_transaksi, &temp.id_tanaman, temp.nama_pembeli, temp.tanggal, &temp.jumlah, &temp.harga_satuan, &temp.total_penjualan) == 7) {
            insertTransaksiNode(temp);
        }
    }

    fclose(fp);
}

void muatBiaya(void) {
    FILE *fp = fopen("../test/biaya.txt", "r");
    if (fp == NULL) {
        printf("[Info] File biaya.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    BiayaProduksi temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%d|%d|%f|%f|%99[^\n]",
                   &temp.id_biaya, &temp.id_tanaman, &temp.jenis, &temp.nilai, &temp.nominal_rupiah, temp.keterangan) == 6) {
            insertBiayaNode(temp);
        }
    }

    fclose(fp);
}

void muatRiwayat(void) {
    FILE *fp = fopen("../test/riwayat_stok.txt", "r");
    if (fp == NULL) {
        printf("[Info] File riwayat_stok.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    NodeLogStok temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%49[^|]|%29[^|]|%f|%f|%f",
                   &temp.id_tanaman, temp.nama_tanaman, temp.sumber, &temp.stok_lama, &temp.perubahan, &temp.stok_baru) == 6) {
            insertLogStokNode(temp);
        }
    }

    fclose(fp);
}

void muatDistribusi(void) {
    FILE *fp = fopen("../test/distribusi.txt", "r");
    if (fp == NULL) {
        printf("[Info] File distribusi.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    Distribusi temp;
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        if (sscanf(baris, "%d|%d|%d|%99[^|]|%49[^|]|%10[^|]|%f|%f|%19[^\n]",
                   &temp.id_distribusi, &temp.id_transaksi, &temp.id_tanaman, temp.tujuan, temp.penerima, temp.tanggal_kirim, &temp.jumlah, &temp.biaya_distribusi, temp.status) == 9) {
            insertDistribusiNode(temp);
        }
    }

    fclose(fp);
}

void muatData(void) {
    muatTanaman();
    muatPanen();
    muatTransaksi();
    muatBiaya();
    muatRiwayat();
    muatDistribusi();
}

// Function untuk mengkoneksikan menyimpan data ke dalam file tanaman.txt
void simpanTanaman(void) {
    FILE *fp = fopen("../test/tanaman.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/tanaman.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID|Nama|Kategori|Satuan|Harga Jual|Stok\n");

    simpanKeFileTanaman(fp);
    fclose(fp);
}

void simpanPanen(void){
    FILE *fp = fopen("../test/panen.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/panen.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID Panen|ID Tanaman|Tanggal|Jumlah Panen|Kualitas|Lokasi\n");

    simpanKeFilePanen(fp);
    fclose(fp);
}

void simpanTransaksi(void) {
    FILE *fp = fopen("../test/penjualan.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/penjualan.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID Transaksi|ID Tanaman|Nama Pembeli|Tanggal|Jumlah|Harga Satuan|Total Penjualan\n");

    simpanKeFileTransaksi(fp);
    fclose(fp);
}

void simpanBiaya(void) {
    FILE *fp = fopen("../test/biaya.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/biaya.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID Biaya|ID Tanaman|Jenis|Nilai|Nominal Rupiah|Keterangan\n");

    simpanKeFileBiaya(fp);
    fclose(fp);
}

void simpanRiwayat(void) {
    FILE *fp = fopen("../test/riwayat_stok.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/riwayat_stok.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID Tanaman|Nama Tanaman|Sumber|Stok Lama|Perubahan|Stok Baru\n");

    simpanKeFileRiwayat(fp);
    fclose(fp);
}

void simpanDistribusi(void) {
    FILE *fp = fopen("../test/distribusi.txt", "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka ../test/distribusi.txt untuk menyimpan.\n");
        return;
    }

    // Tulis ulang header kolom di baris pertama
    fprintf(fp, "ID Distribusi|ID Transaksi|ID Tanaman|Tujuan|Penerima|Tanggal Kirim|Jumlah|Biaya Distribusi|Status\n");

    simpanKeFileDistribusi(fp);
    fclose(fp);
}
void simpanData(void) {
    simpanTanaman();
    simpanPanen();
    simpanTransaksi();
    simpanBiaya();
    simpanRiwayat();
    simpanDistribusi();
}

void bebaskanSemua(void) {//need review
    // Bebaskan semua data dari memori
    freeHashTableTanaman();
    freeHashTablePanen();
    freeHashTableTransaksi();
    freeHashTableBiaya();
    freeLogStok();
    freeHashTableDistribusi();
}
