#include <stdio.h>
#include <stdlib.h>

#include "../include/models.h"
#include "../include/storage_undo.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"
#include "../include/laporan.h"
#include "../include/utils.h"

NodeTanaman *hashTableTanaman[TABLE_SIZE_TANAMAN] = {NULL};
NodePanen *hashTablePanen[TABLE_SIZE_PANEN] = {NULL};
NodeBiaya *headBiaya = NULL, *tailBiaya = NULL;
NodePenjualan *headPenjualan = NULL, *tailPenjualan = NULL;
NodeDistribusi *headDistribusi = NULL, *tailDistribusi = NULL;
NodeRiwayat *topRiwayat = NULL;

static void tampilanMenu(void);
static void pilihanMenu(void);
static void tampilanPenutup(void);

int main(void){
    tentukanDirektoriData();
    muatData();            // auto-load saat startup (F15)
    pilihanMenu();
    tampilanPenutup();
    return 0;
}

static void tampilanMenu(void){
    puts("\n============== FarmCare ==============");
    puts("1. Dashboard");
    puts("2. Kelola Data Tanaman");
    puts("3. Pencatatan Hasil Panen");
    puts("4. Pengelolaan Persediaan");
    puts("5. Biaya Produksi");
    puts("6. Harga Jual");
    puts("7. Penjualan");
    puts("8. Distribusi");
    puts("9. Laporan dan Keuntungan");
    puts("10. Riwayat / Undo");
    puts("11. Simpan Data");
    puts("12. Keluar");
}

static void pilihanMenu(void){
    int Menu = 1;
    int pilih = 0;

    while(Menu){
        int hasilInput;

        // Ulangi sampai input berupa angka 1-12 (EOF dianggap keluar)
        do{
            tampilanMenu();
            hasilInput = inputAngkaBulat("\nPilih menu (1-12): ", &pilih);
            if (hasilInput == -1) {
                pilih = 12;
            } else if (hasilInput == 0) {
                puts("Input harus berupa angka!");
                pilih = 0;
            } else if (pilih < 1 || pilih > 12){
                puts("Pilihan tidak valid, silakan pilih menu 1-12");
            }
        } while(pilih < 1 || pilih > 12);

        switch(pilih){
            case 1: dashboard(); break;
            case 2: menu2KelolaTanaman(); break;
            case 3: menu3PencatatanHasilPanen(); break;
            case 4: menu4PengelolaanPersediaan(); break;
            case 5: menu5BiayaProduksi(); break;
            case 6: menu6HargaJual(); break;
            case 7: menu7Penjualan(); break;
            case 8: menu8Distribusi(); break;
            case 9: tampilkanLaporan(); break;
            case 10: menuRiwayat(); break;
            case 11: simpanData(); break;
            case 12:
                // hasilInput == -1 berarti input berakhir (EOF): keluar tanpa bertanya
                if (hasilInput == -1 || inputKonfirmasi("Yakin ingin keluar? Data akan disimpan otomatis (y/n): ")) {
                    puts("Menutup aplikasi dan menyimpan data...");
                    simpanData();
                    Menu = 0;
                }
                break;
        }
    }
}

static void tampilanPenutup(void){
    puts("Terima kasih telah menggunakan aplikasi FarmCare");
    bebaskanSemua();
}
