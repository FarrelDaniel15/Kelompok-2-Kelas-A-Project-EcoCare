#include <stdio.h>
#include <stdlib.h>

#include "../include/models.h"
#include "../include/storage_undo.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"
#include "../include/laporan.h"

NodeTanaman *hashTableTanaman[TABLE_SIZE_TANAMAN] = {NULL};
NodePanen *hashTablePanen[TABLE_SIZE_PANEN] = {NULL};
NodeBiaya *headBiaya = NULL, *tailBiaya = NULL;
NodePenjualan *headPenjualan = NULL, *tailPenjualan = NULL;
NodeDistribusi *headDistribusi = NULL, *tailDistribusi = NULL;
NodeRiwayat *topRiwayat = NULL;

static void tampilanMenu(void);
static void pilihanMenu(void);
static void tampilanPenutup(void);

int main(){
    muatData();
    pilihanMenu();
    tampilanPenutup();
    return 0;
}

static void tampilanMenu(void){
    puts("\n============== Famcare ==============");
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
    do{
        tampilanMenu();
        printf("\n\nPilih menu (1-12): \n");
        if (scanf("%d", &pilih) != 1) {
        puts("Input harus berupa angka!");

            while (getchar() != '\n');
        pilih = 0;
        continue;
        }
            if (pilih < 1 || pilih > 12){
                puts("pilihan tidak valid, silahkan pilih menu 1-12");
            }
    }   
    while(pilih < 1 || pilih > 12);
    
        switch(pilih){
            case 1: dashboard(); break;
            case 2: menuTanaman(); break;
            case 3: menuPanen(); break;
            case 4: menuStok(); break;
            case 5: menuBiaya(); break;
            case 6: menuHarga(); break;
            case 7: menuPenjualan(); break;
            case 8: menuDistribusi(); break;
            case 9: tampilkanLaporan(); break;
            case 10: menuRiwayat(); break;
            case 11: simpanData(); break;
            case 12: 
            puts("menutup aplikasi dan menyimpan data");
            simpanData();
            Menu = 0;
            break;
        }
    }
}

static void tampilanPenutup(void){
    puts("Terima kasih telah menggunakan aplikasi Farmcare");
    bebaskanSemua();
}
