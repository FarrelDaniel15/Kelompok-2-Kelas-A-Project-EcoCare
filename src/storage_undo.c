#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/models.h"
#include "../include/storage_undo.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"
#include "../include/utils.h"

// =========================================================================
// 0. LOKASI FILE DATA
// =========================================================================
static char direktoriData[256] = "../test/";

// Function fileAda untuk memeriksa apakah sebuah file bisa dibuka
static int fileAda(const char *path) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }
    fclose(fp);
    return 1;
}

// Function tentukanDirektoriData agar program bisa dijalankan dari folder src/ maupun dari root proyek
void tentukanDirektoriData(void) {
    const char *dariEnv = getenv("FARMCARE_DATA");
    if (dariEnv != NULL && dariEnv[0] != '\0' && strlen(dariEnv) < sizeof(direktoriData) - 2) {
        strcpy(direktoriData, dariEnv);
        size_t n = strlen(direktoriData);
        if (direktoriData[n - 1] != '/' && direktoriData[n - 1] != '\\') {
            strcat(direktoriData, "/");
        }
        return;
    }
    if (fileAda("../test/tanaman.txt")) {
        strcpy(direktoriData, "../test/");
    } else if (fileAda("test/tanaman.txt")) {
        strcpy(direktoriData, "test/");
    } else if (fileAda("src/main.c")) {      // dijalankan dari root proyek
        strcpy(direktoriData, "test/");
    } else {                                 // dijalankan dari src/
        strcpy(direktoriData, "../test/");
    }
}

// Function bukaFileData membuka file di dalam direktoriData
static FILE *bukaFileData(const char *nama, const char *mode) {
    char path[300];
    snprintf(path, sizeof(path), "%s%s", direktoriData, nama);
    return fopen(path, mode);
}

// Function untuk mengkoneksikan data dari File
void muatTanaman(void) {
    FILE *fp = bukaFileData("tanaman.txt", "r");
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
    FILE *fp = bukaFileData("panen.txt", "r");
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
    FILE *fp = bukaFileData("penjualan.txt", "r");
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
    FILE *fp = bukaFileData("biaya.txt", "r");
    if (fp == NULL) {
        printf("[Info] File biaya.txt belum ditemukan, memulai dengan data kosong.\n");
        return;
    }

    char baris[256];
    while (fgets(baris, sizeof(baris), fp) != NULL) {
        BiayaProduksi temp;
        memset(&temp, 0, sizeof(temp));
        int jenisBaca;
        float nilaiBaca;

        if (sscanf(baris, "%d|%d|%d|%f|%f|%99[^\r\n]",
                   &temp.id_biaya, &temp.id_tanaman, &jenisBaca, &nilaiBaca,
                   &temp.nominal_rupiah, temp.keterangan) == 6) {
            if (jenisBaca < BIAYA_BIBIT || jenisBaca > BIAYA_LAINNYA) {
                continue;
            }
            temp.jenis = (JenisBiaya)jenisBaca;

            // Isi HANYA anggota union yang aktif sesuai tag 'jenis'
            switch (temp.jenis) {
                case BIAYA_BIBIT:
                case BIAYA_PUPUK:
                    temp.nilai.jumlah_barang = nilaiBaca;
                    break;
                case BIAYA_TENAGA_KERJA:
                    temp.nilai.jumlah_hari_kerja = (int)(nilaiBaca + 0.5f);
                    break;
                case BIAYA_LAINNYA:
                    temp.nilai.biaya_rupiah = nilaiBaca;
                    break;
            }
            insertBiayaNode(temp);
        }
    }

    fclose(fp);
}

void muatRiwayat(void) {
    FILE *fp = bukaFileData("riwayat_stok.txt", "r");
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
    FILE *fp = bukaFileData("distribusi.txt", "r");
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

// Function simpanKeFileData: pola umum penyimpanan (buka -> tulis header -> tulis data -> tutup).
// 'tulis' adalah pointer ke function simpanKeFileXxx milik modul masing-masing.
static int simpanKeFileData(const char *nama, const char *header, void (*tulis)(FILE *)) {
    FILE *fp = bukaFileData(nama, "w");
    if (fp == NULL) {
        printf("[Error] Gagal membuka %s%s untuk menyimpan.\n", direktoriData, nama);
        return 0;
    }

    fprintf(fp, "%s\n", header);   // header kolom di baris pertama (dilewati saat dimuat)
    tulis(fp);

    if (fclose(fp) != 0) {         // fclose juga bisa gagal (disk penuh, dsb.)
        printf("[Error] Gagal menutup %s%s dengan benar.\n", direktoriData, nama);
        return 0;
    }
    return 1;
}

int simpanTanaman(void) {
    return simpanKeFileData("tanaman.txt", "ID|Nama|Kategori|Satuan|Harga Jual|Stok", simpanKeFileTanaman);
}

int simpanPanen(void) {
    return simpanKeFileData("panen.txt", "ID Panen|ID Tanaman|Tanggal|Jumlah Panen|Kualitas|Lokasi", simpanKeFilePanen);
}

int simpanTransaksi(void) {
    return simpanKeFileData("penjualan.txt", "ID Transaksi|ID Tanaman|Nama Pembeli|Tanggal|Jumlah|Harga Satuan|Total Penjualan", simpanKeFileTransaksi);
}

int simpanBiaya(void) {
    return simpanKeFileData("biaya.txt", "ID Biaya|ID Tanaman|Jenis|Nilai|Nominal|Keterangan", simpanKeFileBiaya);
}

int simpanRiwayat(void) {
    return simpanKeFileData("riwayat_stok.txt", "ID Tanaman|Nama Tanaman|Sumber|Stok Lama|Perubahan|Stok Baru", simpanKeFileRiwayat);
}

int simpanDistribusi(void) {
    return simpanKeFileData("distribusi.txt", "ID Distribusi|ID Transaksi|ID Tanaman|Tujuan|Penerima|Tanggal Kirim|Jumlah|Biaya Distribusi|Status", simpanKeFileDistribusi);
}

// Function simpanData: simpan semua file. Return 1 jika semuanya berhasil.
int simpanData(void) {
    int ok = 1;
    ok &= simpanTanaman();
    ok &= simpanPanen();
    ok &= simpanTransaksi();
    ok &= simpanBiaya();
    ok &= simpanRiwayat();
    ok &= simpanDistribusi();

    if (ok) {
        printf("Data berhasil disimpan ke folder %s\n", direktoriData);
    } else {
        printf("PERINGATAN: sebagian data GAGAL disimpan. Periksa pesan error di atas.\n");
    }
    return ok;
}

void bebaskanSemua(void) {
    // Bebaskan semua data dari memori (setiap malloc() punya pasangan free())
    freeHashTableTanaman();
    freeHashTablePanen();
    freeHashTableTransaksi();
    freeHashTableBiaya();
    freeLogStok();
    freeHashTableDistribusi();
    freeRiwayatStack();
}

// =========================================================================
// STACK RIWAYAT TINDAKAN (LIFO) - Menu 10: Riwayat / Undo
// topRiwayat (models.h) adalah puncak stack; push & pop selalu di puncak.
// =========================================================================

// Function pushRiwayat: menambah satu tindakan ke puncak stack
void pushRiwayat(TipeAksi jenis, int id_target, float nilai_lama, const char *deskripsi) {
    NodeRiwayat *baru = (NodeRiwayat*) malloc(sizeof(NodeRiwayat));
    if (baru == NULL) {
        printf("\nPERINGATAN: memori habis, tindakan ini tidak bisa di-undo.\n");
        return;
    }

    baru->jenis_aksi = jenis;
    baru->id_target = id_target;
    baru->nilai_lama = nilai_lama;
    strncpy(baru->deskripsi, deskripsi, sizeof(baru->deskripsi) - 1);
    baru->deskripsi[sizeof(baru->deskripsi) - 1] = '\0';

    baru->next = topRiwayat;
    topRiwayat = baru;
}

// Function popRiwayat: mengambil tindakan di puncak stack. Data disalin ke *hasil lalu node di-free.
int popRiwayat(NodeRiwayat *hasil) {
    if (topRiwayat == NULL) {
        return 0;
    }

    NodeRiwayat *node = topRiwayat;
    topRiwayat = node->next;

    if (hasil != NULL) {
        *hasil = *node;
        hasil->next = NULL;
    }
    free(node);
    return 1;
}

int riwayatKosong(void) {
    return topRiwayat == NULL;
}

void freeRiwayatStack(void) {
    while (topRiwayat != NULL) {
        popRiwayat(NULL);
    }
}

// Function tampilkanRiwayatAksi: urutan dari tindakan TERBARU (puncak) ke terlama
void tampilkanRiwayatAksi(void) {
    printf("\n==================== Riwayat Tindakan (terbaru di atas) ====================\n");
    if (topRiwayat == NULL) {
        printf("Belum ada tindakan yang dapat di-undo pada sesi ini.\n");
    } else {
        int nomor = 1;
        for (NodeRiwayat *curr = topRiwayat; curr != NULL; curr = curr->next) {
            printf("%2d. %s%s\n", nomor, curr->deskripsi, (nomor == 1) ? "   <-- undo berikutnya" : "");
            nomor++;
        }
    }
    printf("============================================================================\n");
}

// Function undoAksiTerakhir: membatalkan tindakan di puncak stack (prinsip LIFO).
// Jika pembatalan tidak mungkin dilakukan, entri dibuang agar stack tidak macet.
void undoAksiTerakhir(void) {
    if (topRiwayat == NULL) {
        printf("\nTidak ada tindakan yang dapat dibatalkan.\n");
        return;
    }

    NodeRiwayat aksi;
    popRiwayat(&aksi);
    printf("\nMembatalkan: %s\n", aksi.deskripsi);

    switch (aksi.jenis_aksi) {
        case AKSI_TAMBAH_TANAMAN: {
            NodeTanaman *tanaman = cariTanamanById(aksi.id_target);
            if (tanaman == NULL) {
                printf("Gagal: tanaman sudah tidak ada. Entri dibuang.\n");
                break;
            }
            if (tanamanMemilikiRelasi(aksi.id_target, NULL, NULL, NULL, NULL) > 0) {
                printf("Gagal: tanaman sudah dipakai oleh catatan lain. Entri dibuang.\n");
                break;
            }
            if (tanaman->data.stok > 0) {
                catatPerubahanStok(tanaman->data.id, tanaman->data.nama, "Undo Tambah Tanaman", tanaman->data.stok, 0.0f);
            }
            hapusTanamanById(aksi.id_target);
            printf("Berhasil: data tanaman dihapus kembali.\n");
            break;
        }

        case AKSI_UBAH_HARGA: {
            NodeTanaman *tanaman = cariTanamanById(aksi.id_target);
            if (tanaman == NULL) {
                printf("Gagal: tanaman sudah tidak ada. Entri dibuang.\n");
                break;
            }
            tanaman->data.harga_jual = aksi.nilai_lama;
            printf("Berhasil: harga jual %s dikembalikan menjadi %s.\n", tanaman->data.nama, teksRupiah(aksi.nilai_lama));
            break;
        }

        case AKSI_TAMBAH_PANEN: {
            NodePanen *panen = cariPanenById(aksi.id_target);
            if (panen == NULL) {
                printf("Gagal: data panen tidak ditemukan. Entri dibuang.\n");
                break;
            }
            NodeTanaman *tanaman = cariTanamanById(panen->data.id_tanaman);
            if (tanaman == NULL) {
                printf("Gagal: tanaman sudah tidak ada. Entri dibuang.\n");
                break;
            }
            if (tanaman->data.stok < panen->data.jumlah_panen) {
                printf("Gagal: stok saat ini (%.2f) lebih kecil dari jumlah panen (%.2f); stok tidak boleh negatif. Entri dibuang.\n",
                       tanaman->data.stok, panen->data.jumlah_panen);
                break;
            }
            float stokLama = tanaman->data.stok;
            tanaman->data.stok -= panen->data.jumlah_panen;
            catatPerubahanStok(tanaman->data.id, tanaman->data.nama, "Undo Panen", stokLama, tanaman->data.stok);
            hapusPanenById(aksi.id_target);
            printf("Berhasil: panen dibatalkan, stok %s kembali ke %.2f.\n", tanaman->data.nama, tanaman->data.stok);
            break;
        }

        case AKSI_TAMBAH_PENJUALAN:
            if (batalkanPenjualanById(aksi.id_target)) {
                printf("Berhasil: penjualan dibatalkan, stok dikembalikan.\n");
            } else {
                printf("Gagal: transaksi tidak ditemukan. Entri dibuang.\n");
            }
            break;

        case AKSI_TAMBAH_DISTRIBUSI:
            if (batalkanDistribusiById(aksi.id_target)) {
                printf("Berhasil: pengiriman dibatalkan.\n");
            } else {
                printf("Gagal: data distribusi tidak ditemukan. Entri dibuang.\n");
            }
            break;
    }
}

// Tampilan MENU 10
void menuRiwayat(void) {
    int opsi;
    do {
        printf("\n========== Riwayat / Undo ==========\n");
        printf("Ketik angka 0 - 2 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Lihat riwayat tindakan\n");
        printf("2. Batalkan (undo) tindakan terakhir\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tampilkanRiwayatAksi();
                break;
            case 2:
                if (topRiwayat == NULL) {
                    printf("\nTidak ada tindakan yang dapat dibatalkan.\n");
                } else {
                    printf("\nTindakan terakhir: %s\n", topRiwayat->deskripsi);
                    if (inputKonfirmasi("Yakin ingin membatalkan tindakan ini? (y/n): ")) {
                        undoAksiTerakhir();
                    } else {
                        printf("Undo dibatalkan.\n");
                    }
                }
                break;
            case 0:
                printf("\nKembali ke menu utama...\n");
                break;
            default:
                printf("\nPilihan tidak valid! Silakan masukkan angka 0 - 2.\n");
                break;
        }
    } while (opsi != 0);
}
