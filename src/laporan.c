#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/models.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"
#include "../include/laporan.h"
#include "../include/utils.h"

#define JUMLAH_BULAN 12   // ukuran array rekap bulanan; indeks 0 = Januari ... 11 = Desember

static const char *NAMA_BULAN[JUMLAH_BULAN] = {
    "Januari", "Februari", "Maret", "April", "Mei", "Juni",
    "Juli", "Agustus", "September", "Oktober", "November", "Desember"
};


/* Menghitung total hasil panen untuk satu tanaman */
static float hitungTotalPanen(int id_tanaman) {
    float total_panen = 0.0f;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            if (curr->data.id_tanaman == id_tanaman) {
                total_panen += curr->data.jumlah_panen;
            }

            curr = curr->next;
        }
    }

    return total_panen;
}

/* Menghitung total jumlah produk yang terjual */
static float hitungTotalTerjual(int id_tanaman) {
    float total_terjual = 0.0f;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total_terjual += curr->data.jumlah;
        }

        curr = curr->next;
    }

    return total_terjual;
}

/* Menghitung total pendapatan penjualan */
static double hitungPendapatan(int id_tanaman) {
    double total_pendapatan = 0.0;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total_pendapatan += hitungNilaiPenjualan(
                curr->data.jumlah,
                curr->data.harga_satuan
            );
        }

        curr = curr->next;
    }

    return total_pendapatan;
}

/*
   Menghitung estimasi keuntungan satu tanaman.

   Biaya produksi dialokasikan secara proporsional:
   biaya produksi x (jumlah terjual / total hasil panen).

   Jumlah terjual dibatasi maksimal sebesar total panen
   agar alokasi biaya tidak melebihi 100%.
*/
static double hitungLabaEstimasi(
    int id_tanaman,
    double *pendapatan,
    double *biaya_produksi,
    double *biaya_dialokasikan,
    double *biaya_distribusi
) {
    float total_panen = hitungTotalPanen(id_tanaman);
    float total_terjual = hitungTotalTerjual(id_tanaman);

    *pendapatan = hitungPendapatan(id_tanaman);

    /* Menggunakan helper yang sudah tersedia di transaksi.c */
    *biaya_produksi = hitungTotalBiayaProduksi(id_tanaman);

    /* Menggunakan helper yang sudah tersedia di transaksi.c */
    *biaya_distribusi = hitungTotalBiayaDistribusi(id_tanaman);

    *biaya_dialokasikan = 0.0;

    if (total_panen > 0.0f) {
        if (total_terjual > total_panen) {
            total_terjual = total_panen;
        }

        *biaya_dialokasikan =
            *biaya_produksi * ((double) total_terjual / total_panen);
    }

    return *pendapatan - *biaya_dialokasikan - *biaya_distribusi;
}

/* Menghitung jumlah tanaman yang terdaftar */
static int hitungJumlahTanaman(void) {
    int jumlah_tanaman = 0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            jumlah_tanaman++;
            curr = curr->next;
        }
    }

    return jumlah_tanaman;
}

/* Menghitung total seluruh hasil panen */
static float hitungSemuaPanen(void) {
    float total_panen = 0.0f;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            total_panen += curr->data.jumlah_panen;
            curr = curr->next;
        }
    }

    return total_panen;
}

/* Menghitung total stok seluruh tanaman */
static float hitungSemuaStok(void) {
    float total_stok = 0.0f;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            total_stok += curr->data.stok;
            curr = curr->next;
        }
    }

    return total_stok;
}

/* Menghitung total pendapatan seluruh penjualan */
static double hitungSemuaPendapatan(void) {
    double total_pendapatan = 0.0;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        total_pendapatan += hitungNilaiPenjualan(
            curr->data.jumlah,
            curr->data.harga_satuan
        );

        curr = curr->next;
    }

    return total_pendapatan;
}

/* Menghitung total estimasi keuntungan seluruh tanaman */
static double hitungSemuaKeuntungan(void) {
    double total_keuntungan = 0.0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            double pendapatan;
            double biaya_produksi;
            double biaya_dialokasikan;
            double biaya_distribusi;

            total_keuntungan += hitungLabaEstimasi(
                curr->data.id,
                &pendapatan,
                &biaya_produksi,
                &biaya_dialokasikan,
                &biaya_distribusi
            );

            curr = curr->next;
        }
    }

    return total_keuntungan;
}

/* Menampilkan klasifikasi keuntungan */
static void tampilkanStatusKeuntungan(double keuntungan) {
    if (keuntungan > 0.0) {
        printf("Untung");
    } else if (keuntungan < 0.0) {
        printf("Rugi");
    } else {
        printf("Impas");
    }
}

/*1. DASHBOARD */

void dashboard(void) {
    printf("\n");
    printf("============================================\n");
    printf("              FARMCARE DASHBOARD            \n");
    printf("============================================\n");

    printf("Jumlah Komoditas       : %d\n",
           hitungJumlahTanaman());

    printf("Total Hasil Panen      : %.2f kg\n",
           hitungSemuaPanen());

    printf("Total Stok Tersedia    : %.2f kg\n",
           hitungSemuaStok());

    printf("Total Nilai Penjualan  : Rp %.0f\n",
           hitungSemuaPendapatan());

    printf("Estimasi Keuntungan    : Rp %.0f\n",
           hitungSemuaKeuntungan());

    printf("============================================\n");
}

/*2. LAPORAN HASIL PANEN */

static void laporanPanen(void) {
    printf("\n========== LAPORAN HASIL PANEN ==========\n");

    int ada_data = 0;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            NodeTanaman *tanaman =
                cariTanamanById(curr->data.id_tanaman);

            printf("\nID Panen    : %d\n",
                   curr->data.id_panen);

            printf("Tanaman     : %s\n",
                   tanaman != NULL ? tanaman->data.nama : "Tidak ditemukan");

            printf("Tanggal     : %s\n",
                   curr->data.tanggal);

            printf("Jumlah      : %.2f %s\n",
                   curr->data.jumlah_panen,
                   tanaman != NULL ? tanaman->data.satuan : "");

            printf("Kualitas    : %s\n",
                   curr->data.kualitas);

            printf("Lokasi      : %s\n",
                   curr->data.lokasi);

            printf("-----------------------------------------\n");

            ada_data = 1;
            curr = curr->next;
        }
    }

    if (!ada_data) {
        printf("Belum ada data panen.\n");
    }
}

/*3. LAPORAN PERSEDIAAN/STOK */

static void laporanStok(void) {
    printf("\n========== LAPORAN PERSEDIAAN ==========\n");

    int ada_data = 0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            printf("\nID Tanaman : %d\n", curr->data.id);
            printf("Nama       : %s\n", curr->data.nama);
            printf("Kategori   : %s\n", curr->data.kategori);
            printf("Stok       : %.2f kg\n", curr->data.stok);

            printf("-----------------------------------------\n");

            ada_data = 1;
            curr = curr->next;
        }
    }

    if (!ada_data) {
        printf("Belum ada data tanaman.\n");
    }
}

/*4. LAPORAN PENJUALAN */

static void laporanPenjualan(void) {
    printf("\n========== LAPORAN PENJUALAN ==========\n");

    NodePenjualan *curr = headPenjualan;
    double total_penjualan = 0.0;
    int ada_data = 0;

    while (curr != NULL) {
        NodeTanaman *tanaman =
            cariTanamanById(curr->data.id_tanaman);

        double nilai_penjualan = hitungNilaiPenjualan(
            curr->data.jumlah,
            curr->data.harga_satuan
        );

        printf("\nID Transaksi : %d\n",
               curr->data.id_transaksi);

        printf("Tanaman      : %s\n",
               tanaman != NULL ? tanaman->data.nama : "Tidak ditemukan");

        printf("Pembeli      : %s\n",
               curr->data.nama_pembeli);

        printf("Tanggal      : %s\n",
               curr->data.tanggal);

        printf("Jumlah       : %.2f kg\n",
               curr->data.jumlah);

        printf("Harga Satuan : Rp %.0f\n",
               curr->data.harga_satuan);

        printf("Total        : Rp %.0f\n",
               nilai_penjualan);

        printf("-----------------------------------------\n");

        total_penjualan += nilai_penjualan;
        ada_data = 1;
        curr = curr->next;
    }

    if (!ada_data) {
        printf("Belum ada data penjualan.\n");
    }

    printf("\nTOTAL PENJUALAN: Rp %.0f\n", total_penjualan);
}

/*5. LAPORAN DISTRIBUSI */

static void laporanDistribusi(void) {
    printf("\n========== LAPORAN DISTRIBUSI ==========\n");

    NodeDistribusi *curr = headDistribusi;
    double total_biaya = 0.0;
    int ada_data = 0;

    while (curr != NULL) {
        NodeTanaman *tanaman =
            cariTanamanById(curr->data.id_tanaman);

        printf("\nID Distribusi : %d\n",
               curr->data.id_distribusi);

        printf("ID Transaksi  : %d\n",
               curr->data.id_transaksi);

        printf("Tanaman       : %s\n",
               tanaman != NULL ? tanaman->data.nama : "Tidak ditemukan");

        printf("Tujuan        : %s\n",
               curr->data.tujuan);

        printf("Penerima      : %s\n",
               curr->data.penerima);

        printf("Tanggal Kirim : %s\n",
               curr->data.tanggal_kirim);

        printf("Jumlah        : %.2f kg\n",
               curr->data.jumlah);

        printf("Biaya         : Rp %.0f\n",
               curr->data.biaya_distribusi);

        printf("Status        : %s\n",
               curr->data.status);

        printf("-----------------------------------------\n");

        total_biaya += curr->data.biaya_distribusi;
        ada_data = 1;
        curr = curr->next;
    }

    if (!ada_data) {
        printf("Belum ada data distribusi.\n");
    }

    printf("\nTOTAL BIAYA DISTRIBUSI: Rp %.0f\n", total_biaya);
}

/*6. LAPORAN KEUNTUNGAN */

static void laporanKeuntungan(void) {
    printf("\n========== LAPORAN KEUNTUNGAN ==========\n");

    double total_pendapatan = 0.0;
    double total_biaya_produksi = 0.0;
    double total_biaya_dialokasikan = 0.0;
    double total_biaya_distribusi = 0.0;
    double total_keuntungan = 0.0;

    int ada_data = 0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            double pendapatan;
            double biaya_produksi;
            double biaya_dialokasikan;
            double biaya_distribusi;

            double keuntungan = hitungLabaEstimasi(
                curr->data.id,
                &pendapatan,
                &biaya_produksi,
                &biaya_dialokasikan,
                &biaya_distribusi
            );

            printf("\nTanaman              : %s\n",
                   curr->data.nama);

            printf("Pendapatan           : Rp %.0f\n",
                   pendapatan);

            printf("Total Biaya Produksi : Rp %.0f\n",
                   biaya_produksi);

            printf("Biaya Dialokasikan   : Rp %.0f\n",
                   biaya_dialokasikan);

            printf("Biaya Distribusi     : Rp %.0f\n",
                   biaya_distribusi);

            printf("Estimasi Keuntungan  : Rp %.0f\n",
                   keuntungan);

            if (pendapatan > 0.0) {
                printf("Persentase Keuntungan: %.2f%%\n",
                       (keuntungan / pendapatan) * 100.0);
            }

            printf("Status               : ");
            tampilkanStatusKeuntungan(keuntungan);
            printf("\n");

            printf("-----------------------------------------\n");

            total_pendapatan += pendapatan;
            total_biaya_produksi += biaya_produksi;
            total_biaya_dialokasikan += biaya_dialokasikan;
            total_biaya_distribusi += biaya_distribusi;
            total_keuntungan += keuntungan;

            ada_data = 1;
            curr = curr->next;
        }
    }

    if (!ada_data) {
        printf("Belum ada data tanaman.\n");
        return;
    }

    printf("\n============== TOTAL KESELURUHAN ==============\n");

    printf("Total Pendapatan          : Rp %.0f\n",
           total_pendapatan);

    printf("Total Biaya Produksi      : Rp %.0f\n",
           total_biaya_produksi);

    printf("Total Biaya Dialokasikan  : Rp %.0f\n",
           total_biaya_dialokasikan);

    printf("Total Biaya Distribusi    : Rp %.0f\n",
           total_biaya_distribusi);

    printf("TOTAL ESTIMASI KEUNTUNGAN : Rp %.0f\n",
           total_keuntungan);

    if (total_pendapatan > 0.0) {
        printf("Persentase Keuntungan     : %.2f%%\n",
               (total_keuntungan / total_pendapatan) * 100.0);
    }

    printf("Status                    : ");
    tampilkanStatusKeuntungan(total_keuntungan);
    printf("\n");

    printf("================================================\n");
}

/*7. REKAP BULANAN (array berbatas tetap: 12 bulan) */

/* Mengambil nomor bulan (1-12) dan tahun dari tanggal DD-MM-YYYY */
static int ambilBulanTahun(const char *tanggal, int *tahun) {
    if (strlen(tanggal) != 10) {
        return 0;
    }
    int bulan = atoi(tanggal + 3);
    *tahun = atoi(tanggal + 6);
    return (bulan >= 1 && bulan <= 12) ? bulan : 0;
}

static void laporanRekapBulanan(void) {
    int tahun_target;

    if (inputAngkaBulat("\nMasukkan tahun (contoh 2026): ", &tahun_target) != 1 ||
        tahun_target < 2000 || tahun_target > 2100) {
        printf("Tahun tidak valid.\n");
        return;
    }

    /* Indeks array = bulan - 1 */
    float panen_per_bulan[JUMLAH_BULAN] = {0};
    double penjualan_per_bulan[JUMLAH_BULAN] = {0};
    double distribusi_per_bulan[JUMLAH_BULAN] = {0};

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        for (NodePanen *curr = hashTablePanen[i]; curr != NULL; curr = curr->next) {
            int tahun;
            int bulan = ambilBulanTahun(curr->data.tanggal, &tahun);
            if (bulan > 0 && tahun == tahun_target) {
                panen_per_bulan[bulan - 1] += curr->data.jumlah_panen;
            }
        }
    }

    for (NodePenjualan *curr = headPenjualan; curr != NULL; curr = curr->next) {
        int tahun;
        int bulan = ambilBulanTahun(curr->data.tanggal, &tahun);
        if (bulan > 0 && tahun == tahun_target) {
            penjualan_per_bulan[bulan - 1] += hitungNilaiPenjualan(curr->data.jumlah, curr->data.harga_satuan);
        }
    }

    for (NodeDistribusi *curr = headDistribusi; curr != NULL; curr = curr->next) {
        int tahun;
        int bulan = ambilBulanTahun(curr->data.tanggal_kirim, &tahun);
        if (bulan > 0 && tahun == tahun_target) {
            distribusi_per_bulan[bulan - 1] += curr->data.biaya_distribusi;
        }
    }

    float total_panen = 0.0f;
    double total_penjualan = 0.0, total_distribusi = 0.0;

    printf("\n=============== REKAP BULANAN TAHUN %d ===============\n", tahun_target);
    printf("%-10s | %-12s | %-16s | %-14s\n", "Bulan", "Total Panen", "Nilai Penjualan", "Biaya Distrib.");
    printf("-------------------------------------------------------------\n");

    for (int b = 0; b < JUMLAH_BULAN; b++) {
        printf("%-10s | %-12.2f | %-16s | %-14s\n",
               NAMA_BULAN[b], panen_per_bulan[b],
               teksRupiah(penjualan_per_bulan[b]), teksRupiah(distribusi_per_bulan[b]));
        total_panen += panen_per_bulan[b];
        total_penjualan += penjualan_per_bulan[b];
        total_distribusi += distribusi_per_bulan[b];
    }

    printf("-------------------------------------------------------------\n");
    printf("%-10s | %-12.2f | %-16s | %-14s\n",
           "TOTAL", total_panen, teksRupiah(total_penjualan), teksRupiah(total_distribusi));
    printf("=============================================================\n");
}

/*7. MENU LAPORAN */

void tampilkanLaporan(void) {
    int pilihan;

    do {
        printf("\n");
        printf("=========================================\n");
        printf("              MENU LAPORAN               \n");
        printf("=========================================\n");
        printf("1. Laporan Hasil Panen\n");
        printf("2. Laporan Persediaan / Stok\n");
        printf("3. Laporan Penjualan\n");
        printf("4. Laporan Distribusi\n");
        printf("5. Laporan Keuntungan\n");
        printf("6. Rekap Bulanan (12 bulan)\n");
        printf("0. Kembali ke Menu Utama\n");
        printf("=========================================\n");

        int hasilInput = inputAngkaBulat("Pilih laporan: ", &pilihan);
        if (hasilInput == -1) {
            pilihan = 0;
        } else if (hasilInput == 0) {
            printf("Input harus berupa angka!\n");
            pilihan = -1;
            continue;
        }

        switch (pilihan) {
            case 1:
                laporanPanen();
                break;

            case 2:
                laporanStok();
                break;

            case 3:
                laporanPenjualan();
                break;

            case 4:
                laporanDistribusi();
                break;

            case 5:
                laporanKeuntungan();
                break;

            case 6:
                laporanRekapBulanan();
                break;

            case 0:
                printf("Kembali ke menu utama...\n");
                break;

            default:
                printf("Pilihan tidak valid!\n");
                break;
        }

    } while (pilihan != 0);
}
