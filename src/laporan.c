
#include <stdio.h>
#include <stdlib.h>

#include "../include/models.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"
#include "../include/laporan.h"

/* Functions */

/* Nama bulan untuk rekapitulasi 12 bulan */
static const char *NAMA_BULAN[12] = {
    "Januari", "Februari", "Maret", "April",
    "Mei", "Juni", "Juli", "Agustus",
    "September", "Oktober", "November", "Desember"
};

/* Menghitung total hasil panen satu tanaman */
static float hitungTotalPanen(int id_tanaman) {
    float total = 0.0f;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            if (curr->data.id_tanaman == id_tanaman) {
                total += curr->data.jumlah_panen;
            }

            curr = curr->next;
        }
    }

    return total;
}

/* Menghitung total produk yang terjual satu tanaman */
static float hitungTotalTerjual(int id_tanaman) {
    float total = 0.0f;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total += curr->data.jumlah;
        }

        curr = curr->next;
    }

    return total;
}

/* Menghitung pendapatan penjualan satu tanaman */
static double hitungPendapatan(int id_tanaman) {
    double total = 0.0;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total += hitungNilaiPenjualan(
                curr->data.jumlah,
                curr->data.harga_satuan
            );
        }

        curr = curr->next;
    }

    return total;
}

/*
   Menghitung estimasi keuntungan satu tanaman.

   Alokasi biaya produksi:
   Total biaya produksi x (jumlah terjual / total hasil panen).

   Jumlah terjual dibatasi maksimal sebesar total panen.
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

    /* Memakai fungsi perhitungan dari transaksi.c */
    *biaya_produksi = hitungTotalBiayaProduksi(id_tanaman);

    /* Memakai fungsi perhitungan dari transaksi.c */
    *biaya_distribusi = hitungTotalBiayaDistribusi(id_tanaman);

    *biaya_dialokasikan = 0.0;

    if (total_panen > 0.0f) {
        if (total_terjual > total_panen) {
            total_terjual = total_panen;
        }

        *biaya_dialokasikan =
            *biaya_produksi *
            ((double)total_terjual / total_panen);
    }

    return *pendapatan
           - *biaya_dialokasikan
           - *biaya_distribusi;
}

/* Menghitung jumlah tanaman */
static int hitungJumlahTanaman(void) {
    int total = 0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            total++;
            curr = curr->next;
        }
    }

    return total;
}

/* Menghitung seluruh hasil panen */
static float hitungSemuaPanen(void) {
    float total = 0.0f;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            total += curr->data.jumlah_panen;
            curr = curr->next;
        }
    }

    return total;
}

/* Menghitung seluruh stok */
static float hitungSemuaStok(void) {
    float total = 0.0f;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            total += curr->data.stok;
            curr = curr->next;
        }
    }

    return total;
}

/* Menghitung seluruh pendapatan penjualan */
static double hitungSemuaPendapatan(void) {
    double total = 0.0;
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        total += hitungNilaiPenjualan(
            curr->data.jumlah,
            curr->data.harga_satuan
        );

        curr = curr->next;
    }

    return total;
}

/* Menghitung estimasi keuntungan seluruh tanaman */
static double hitungSemuaKeuntungan(void) {
    double total = 0.0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            double pendapatan;
            double biaya_produksi;
            double biaya_dialokasikan;
            double biaya_distribusi;

            total += hitungLabaEstimasi(
                curr->data.id,
                &pendapatan,
                &biaya_produksi,
                &biaya_dialokasikan,
                &biaya_distribusi
            );

            curr = curr->next;
        }
    }

    return total;
}

/* Menampilkan status keuntungan */
static void tampilkanStatusKeuntungan(double keuntungan) {
    if (keuntungan > 0.0) {
        printf("Untung");
    } else if (keuntungan < 0.0) {
        printf("Rugi");
    } else {
        printf("Impas");
    }
}

/* 1. Dashboard */

void dashboard(void) {
    printf("\n");
    printf("============================================\n");
    printf("              FARMCARE DASHBOARD            \n");
    printf("============================================\n");

    printf("Jumlah Komoditas       : %d\n",
           hitungJumlahTanaman());

    printf("Total Hasil Panen      : %.2f\n",
           hitungSemuaPanen());

    printf("Total Stok Tersedia    : %.2f\n",
           hitungSemuaStok());

    printf("Total Nilai Penjualan  : Rp %.0f\n",
           hitungSemuaPendapatan());

    printf("Estimasi Keuntungan    : Rp %.0f\n",
           hitungSemuaKeuntungan());

    printf("============================================\n");
}

/* 2. Laporan Hasil Panen */

/* Menampilkan seluruh catatan hasil panen */
static void laporanPanenDetail(void) {
    printf("\n========== LAPORAN HASIL PANEN ==========\n");

    int ada_data = 0;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            NodeTanaman *tanaman =
                cariTanamanById(curr->data.id_tanaman);

            printf("\nID Panen : %d\n",
                   curr->data.id_panen);

            printf("Tanaman  : %s\n",
                   tanaman != NULL
                   ? tanaman->data.nama
                   : "Tidak ditemukan");

            printf("Tanggal  : %s\n",
                   curr->data.tanggal);

            printf("Jumlah   : %.2f %s\n",
                   curr->data.jumlah_panen,
                   tanaman != NULL
                   ? tanaman->data.satuan
                   : "");

            printf("Kualitas : %s\n",
                   curr->data.kualitas);

            printf("Lokasi   : %s\n",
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

/* 2,5. Rekap Panen*/
static void laporanRekapPanenBulanan(void) {
    float total_panen[12] = {0};
    int jumlah_catatan[12] = {0};

    int tahun;

    printf("\n========== REKAP PANEN BULANAN ==========\n");
    printf("Masukkan tahun yang ingin ditampilkan: ");

    if (scanf("%d", &tahun) != 1) {
        printf("Input tahun tidak valid.\n");

        int karakter;
        while ((karakter = getchar()) != '\n' &&
               karakter != EOF) {
        }

        return;
    }

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];

        while (curr != NULL) {
            int hari, bulan, tahun_data;

            if (sscanf(
                    curr->data.tanggal,
                    "%2d-%2d-%4d",
                    &hari,
                    &bulan,
                    &tahun_data
                ) == 3) {

                if (tahun_data == tahun &&
                    bulan >= 1 &&
                    bulan <= 12) {

                    total_panen[bulan - 1] +=
                        curr->data.jumlah_panen;

                    jumlah_catatan[bulan - 1]++;
                }
            }

            curr = curr->next;
        }
    }

    printf("\nRekapitulasi Panen Tahun %d\n", tahun);
    printf("-----------------------------------------------\n");
    printf("%-15s | %-15s | %-12s\n",
           "Bulan", "Total Panen", "Catatan");
    printf("-----------------------------------------------\n");

    float total_tahun = 0.0f;
    int jumlah_tahun = 0;

    for (int i = 0; i < 12; i++) {
        printf("%-15s | %-15.2f | %-12d\n",
               NAMA_BULAN[i],
               total_panen[i],
               jumlah_catatan[i]);

        total_tahun += total_panen[i];
        jumlah_tahun += jumlah_catatan[i];
    }

    printf("-----------------------------------------------\n");
    printf("%-15s | %-15.2f | %-12d\n",
           "TOTAL",
           total_tahun,
           jumlah_tahun);

    printf("-----------------------------------------------\n");
}

/* Menampilkan laporan panen dan rekap bulanan */
static void laporanPanen(void) {
    int ada_data = 0;

    /* Periksa apakah terdapat data panen */
    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        if (hashTablePanen[i] != NULL) {
            ada_data = 1;
            break;
        }
    }

    /* Jika tidak ada data, hentikan laporan */
    if (!ada_data) {
        printf("\n========== LAPORAN HASIL PANEN ==========\n");
        printf("Belum ada data panen.\n");
        return;
    }

    /* Jika ada data, tampilkan laporan */
    laporanPanenDetail();
    laporanRekapPanenBulanan();
}

/* 3. Laporan Persediaan/Stok */

static void laporanStok(void) {
    printf("\n========== LAPORAN PERSEDIAAN ==========\n");

    int ada_data = 0;

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];

        while (curr != NULL) {
            printf("\nID Tanaman : %d\n", curr->data.id);
            printf("Nama       : %s\n", curr->data.nama);
            printf("Kategori   : %s\n", curr->data.kategori);
            printf("Stok       : %.2f %s\n",
                   curr->data.stok,
                   curr->data.satuan);

            printf("-----------------------------------------\n");

            ada_data = 1;
            curr = curr->next;
        }
    }

    if (!ada_data) {
        printf("Belum ada data tanaman.\n");
    }
}

/* 4. Laporan Penjualan */

static void laporanPenjualan(void) {
    printf("\n========== LAPORAN PENJUALAN ==========\n");

    NodePenjualan *curr = headPenjualan;

    double total_penjualan = 0.0;
    int ada_data = 0;

    while (curr != NULL) {
        NodeTanaman *tanaman =
            cariTanamanById(curr->data.id_tanaman);

        double nilai = hitungNilaiPenjualan(
            curr->data.jumlah,
            curr->data.harga_satuan
        );

        printf("\nID Transaksi : %d\n",
               curr->data.id_transaksi);

        printf("Tanaman      : %s\n",
               tanaman != NULL
               ? tanaman->data.nama
               : "Tidak ditemukan");

        printf("Pembeli      : %s\n",
               curr->data.nama_pembeli);

        printf("Tanggal      : %s\n",
               curr->data.tanggal);

        printf("Jumlah       : %.2f %s\n",
               curr->data.jumlah,
               tanaman != NULL
               ? tanaman->data.satuan
               : "");

        printf("Harga Satuan : Rp %.0f\n",
               curr->data.harga_satuan);

        printf("Total        : Rp %.0f\n", nilai);

        printf("-----------------------------------------\n");

        total_penjualan += nilai;
        ada_data = 1;
        curr = curr->next;
    }

    if (!ada_data) {
        printf("Belum ada data penjualan.\n");
    }

    printf("\nTOTAL PENJUALAN: Rp %.0f\n",
           total_penjualan);
}

/*  5. Laporan Distribusi */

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
               tanaman != NULL
               ? tanaman->data.nama
               : "Tidak ditemukan");

        printf("Tujuan        : %s\n",
               curr->data.tujuan);

        printf("Penerima      : %s\n",
               curr->data.penerima);

        printf("Tanggal Kirim : %s\n",
               curr->data.tanggal_kirim);

        printf("Jumlah        : %.2f %s\n",
               curr->data.jumlah,
               tanaman != NULL
               ? tanaman->data.satuan
               : "");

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

    printf("\nTOTAL BIAYA DISTRIBUSI: Rp %.0f\n",
           total_biaya);
}

/* 6. Laporan Keuntungan */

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

    printf("Status                    : ");
    tampilkanStatusKeuntungan(total_keuntungan);
    printf("\n");

    printf("================================================\n");
}

/* 7. Menu Laporan */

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
        printf("0. Kembali ke Menu Utama\n");
        printf("=========================================\n");
        printf("Pilih laporan: ");

        if (scanf("%d", &pilihan) != 1) {
            printf("Input harus berupa angka!\n");

            int karakter;
            while ((karakter = getchar()) != '\n' &&
                   karakter != EOF) {
            }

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

            case 0:
                printf("Kembali ke menu utama...\n");
                break;

            default:
                printf("Pilihan tidak valid!\n");
                break;
        }

    } while (pilihan != 0);
}
