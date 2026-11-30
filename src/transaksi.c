#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "models.h"
#include "storage_undo.h"
#include "tanaman.h"
#include "transaksi.h"

//sebagai status dari transaksi
static const char *STATUS_DISTRIBUSI = {"Diproses", "Dalam perjalanan", "Terkirim"};

//membuat fungsi batas barisnya
void baris(){
    puts("------------------------------------------------------------------------");
}

/*bagian Node penjualan yang berisi function tambah penjualan, cari penjualan, hapus penjualan, bebaskan penjualan, id berikutnya*/
NodePenjualan *tambahNodePenjualan (TransaksiPenjualan *tanaman){
        NodePenjualan *penjualanBaru = (NodePenjualan *) malloc(sizeof(NodePenjualan));
        if(penjualanBaru == NULL){
            puts(" ! Memori tidak cukup. ");
            return NULL;
        }
        penjualanBaru -> data = *tanaman;
        penjualanBaru -> next = NULL;
        penjualanBaru -> prev = tailPenjualan;
        if(tailPenjualan == NULL) headPenjualan = penjualanBaru;
        else tailPenjualan -> next = penjualanBaru;
        tailPenjualan = penjualanBaru;
        return penjualanBaru;
}

NodePenjualan *cariPenjualan (int id){
    for(NodePenjualan *p = headPenjualan; p != NULL; p = p -> next){
        if(p -> data.id_transaksi == id) return p;
        return NULL;
    }
}

int hapusNodePenjualan(int id){
    NodePenjualan *p = cariPenjualan(id);
    if(p == NULL) return 0;
    if(p -> prev != NULL){
        p -> prev -> next = p -> next;
    } else { 
        headPenjualan = p -> next;
    }
    if(p -> next != NULL){
        p -> next -> prev = p -> prev;
    }else{
        tailPenjualan = p -> prev;
    }
    free(p);
    return 1;
}

void bebaskanPenjualan(){
    NodePenjualan *p = headPenjualan;
    while (p != NULL){
        NodePenjualan *tmp = p -> next;
        free(p);
        p = tmp;
    }
    headPenjualan = tailPenjualan = NULL;
}

int idPenjualanBerikutnya(){
    int maksimum = 0;
    for(NodePenjualan *p = headPenjualan; p; p = p -> next)
        if(p -> data.id_transaksi > maksimum){
            maksimum = p -> data.id_transaksi;
        }
    return maksimum + 1;
}

/*bagian Node distribusi*/
NodeDistribusi *tambahNodeDistribusi(Distribusi *dist){
    NodeDistribusi *distribusiBaru = (NodeDistribusi *) malloc(sizeof(NodeDistribusi));
    if(distribusiBaru == NULL){
        puts(" ! Memori tidak cukup. ");
        return NULL;
    }
    distribusiBaru -> data = *dist;
    distribusiBaru -> next = NULL;
    distribusiBaru -> prev = tailDistribusi;
    if(tailDistribusi == NULL){
        headDistribusi = distribusiBaru;
    }else{
        tailDistribusi -> next = distribusiBaru;
    }
    tailDistribusi = distribusiBaru;
    return distribusiBaru;
}

NodeDistribusi *cariDistribusi(int id){
    for(NodeDistribusi *p = headDistribusi; p != NULL; p = p ->next)
        if(p -> data.id_distribusi == id){
            return p;
        }
    return NULL;
}

int hapusNodeDistribusi(int id){
    NodeDistribusi *p = cariDistribusi(id);
    if(p == NULL) return 0;
    if(p -> prev != NULL){
        p -> prev -> next = p -> next;
    } else{
        headDistribusi = p -> next;
    }
    if(p -> next != NULL){
        p -> next -> prev = p -> prev;
    }else{
        tailDistribusi = p -> prev;
    }
    free(p);
    return 1;
}

void bebaskanDistribusi(){
    NodeDistribusi *p = headDistribusi;
    while(p != NULL){
        NodeDistribusi *tmp = p -> next;
        free(p);
        p = tmp; 
    }
    headDistribusi = tailDistribusi = NULL;
}

int idBerikutnyaDistribusi(){
    int maximum = 0;
    for(NodeDistribusi *p = headDistribusi; p; p -> next){
        if(p -> data.id_distribusi > maximum){
            maximum = p -> data.id_distribusi;
        }
        return maximum + 1;
    }
}

/*bagian penjualan*/
float hitungNilaiPenjualan(float jumlah, float harga){
    return jumlah * harga;
}

void tampilanPenjualan(char *periode){
    int jumlahData = 0;
    double total = 0.0;
    garis();
    printf("%-5s %-11s %-16s %-14s %9s %-14s\n", "ID", "Tanggal", "Tanaman, Pembeli", "Jumlah", "Total");
    garis();
    for(NodePenjualan *p = headPenjualan; p; p -> next){
        if( ! cocokPeriode(p -> data.tanggal, periode)) continue;
        NodeTanaman *tanaman = cariTanamanById(p -> data.id_tanaman);
        printf("%-5d %-11s %-16s %-14s %9.2f %-14s\n", p -> data.nama_pembeli, p -> data.jumlah, rp(p -> data.total_penjualan));
        total += p -> data.total_penjualan;
        jumlahData++;
    }
    if(jumlahData == 0) puts(" (Tidak ada transaksi pada periode ini)");
    else printf("Total nilai penjualan %s (%d transaksi)\n", rp(total), jumlahData);
    garis();
}

