#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/models.h"
#include "../include/tanaman.h"
#include "../include/storage_undo.h"
#include "../include/utils.h"

int id_panen_terakhir = 1;
NodeLogStok *headLogStok = NULL;

// =========================================================================
// 1. HELPER HASH TABLE & OPERASI DASAR TANAMAN
// =========================================================================

// Function hashTanaman untuk melakukan hashing index dengan menggunakan id
unsigned int hashTanaman(int id) {
    if (id < 0) {
        id = -id;
    }
    return (unsigned int)id % TABLE_SIZE_TANAMAN;
}

// Function insertTanamanNode untuk load seluruh node doubly linked lists yang diimplementasikan dengan hash-table
void insertTanamanNode(Tanaman data) {
    unsigned int index = hashTanaman(data.id);
    NodeTanaman *baru = (NodeTanaman*) malloc(sizeof(NodeTanaman));
    if (baru == NULL) {
        printf("\nERROR: Gagal mengalokasikan memori untuk data tanaman!\n");
        return;
    }

    baru->data = data;
    baru->prev = NULL;
    baru->next = hashTableTanaman[index];

    if (hashTableTanaman[index] != NULL) {
        hashTableTanaman[index]->prev = baru;
    }
    hashTableTanaman[index] = baru;
    return;
}

// Function cariTanamanById untuk mencari data tanaman berdasarkan ID
NodeTanaman* cariTanamanById(int id) {
    unsigned int index = hashTanaman(id);
    NodeTanaman* curr = hashTableTanaman[index];

    while (curr != NULL) {
        if (curr->data.id == id) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

// Function hapusTanamanById untuk hapus tanaman berdasarkan ID
void hapusTanamanById(int id) {
    unsigned int index = hashTanaman(id);
    NodeTanaman* curr = hashTableTanaman[index];

    while (curr != NULL) {
        if (curr->data.id == id) {
            if (curr->prev != NULL) {
                curr->prev->next = curr->next;
            } else {
                hashTableTanaman[index] = curr->next;
            }

            if (curr->next != NULL) {
                curr->next->prev = curr->prev;
            }

            free(curr);
            return;
        }
        curr = curr->next;
    }
    return;
}

// Function simpanKeFileTanaman untuk menyimpan semua data tanaman ke dalam file
void simpanKeFileTanaman(FILE *fp) {
    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            fprintf(fp, "%d|%s|%s|%s|%.2f|%.2f\n",
                    curr->data.id,
                    curr->data.nama,
                    curr->data.kategori,
                    curr->data.satuan,
                    curr->data.harga_jual,
                    curr->data.stok);
            curr = curr->next;
        }
    }
}

// Function freeHashTableTanaman untuk membebaskan seluruh memori DMA pada hashTableTanaman
void freeHashTableTanaman(void) {
    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            NodeTanaman *temp = curr;
            curr = curr->next;
            free(temp);
        }
        hashTableTanaman[i] = NULL;
    }
}


// =========================================================================
// 2. HELPER HASH TABLE & OPERASI DASAR PANEN
// =========================================================================

// Function hashPanen untuk melakukan hashing index dengan menggunakan id
unsigned int hashPanen(int id_panen) {
    if (id_panen < 0) {
        id_panen = -id_panen;
    }
    return (unsigned int)id_panen % TABLE_SIZE_PANEN;
}

// Function insertPanenNode untuk load seluruh data dari file.txt menjadi sebuah hash table dengan bucket berupa doubly linked lists
void insertPanenNode(DataPanen data) {
    unsigned int index = hashPanen(data.id_panen);
    NodePanen *baru = (NodePanen*) malloc(sizeof(NodePanen));
    if (baru == NULL) {
        printf("\nERROR: Program gagal mengalokasikan memori untuk data panen!\n");
        return;
    }

    baru->data = data;
    baru->prev = NULL;
    baru->next = hashTablePanen[index];

    if (baru->data.id_panen >= id_panen_terakhir) {
        id_panen_terakhir = baru->data.id_panen + 1;
    }

    if (hashTablePanen[index] != NULL) {
        hashTablePanen[index]->prev = baru;
    }
    hashTablePanen[index] = baru;
    return;
}

// Function cariPanenById untuk mencari data panen berdasarkan ID panen yang diberikan lalu mengembalikan NodePanen yang sesuai
NodePanen *cariPanenById(int id_panen) {
    unsigned int index = hashPanen(id_panen);
    NodePanen *curr = hashTablePanen[index];

    while (curr != NULL) {
        if (curr->data.id_panen == id_panen) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

// Function hapusPanenById untuk menghapus data panen berdasarkan ID panen yang akan digunakan saat proses (undo)
void hapusPanenById(int id_panen) {
    unsigned int index = hashPanen(id_panen);
    NodePanen *curr = hashTablePanen[index];

    while (curr != NULL) {
        if (curr->data.id_panen == id_panen) {
            if (curr->prev != NULL) {
                curr->prev->next = curr->next;
            } else {
                hashTablePanen[index] = curr->next;
            }

            if (curr->next != NULL) {
                curr->next->prev = curr->prev;
            }
            free(curr);
            return;
        }
        curr = curr->next;
    }
    return;
}

// Function simpanKeFilePanen untuk menyimpan semua data panen ke dalam file
void simpanKeFilePanen(FILE *fp) {
    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];
        while (curr != NULL) {
            fprintf(fp, "%d|%d|%s|%.2f|%s|%s\n",
                    curr->data.id_panen,
                    curr->data.id_tanaman,
                    curr->data.tanggal,
                    curr->data.jumlah_panen,
                    curr->data.kualitas,
                    curr->data.lokasi);
            curr = curr->next;
        }
    }
}

// Function freeHashTablePanen untuk membebaskan seluruh memori DMA pada hashTablePanen
void freeHashTablePanen(void) {
    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];
        while (curr != NULL) {
            NodePanen *temp = curr;
            curr = curr->next;
            free(temp);
        }
        hashTablePanen[i] = NULL;
    }
    id_panen_terakhir = 1;
}


// =========================================================================
// 3. HELPER LOG PERUBAHAN STOK
// =========================================================================

// Function catatPerubahanStok untuk mencatat seluruh kegiatan yang mengubah stok sebuah komoditas (insert di head / LIFO)
void catatPerubahanStok(int id_tanaman, const char *nama_tanaman, const char *sumber, float stok_lama, float stok_baru) {
    if (stok_lama == stok_baru) {
        return;
    }

    NodeLogStok *baru = (NodeLogStok*) malloc(sizeof(NodeLogStok));
    if (baru == NULL) {
        return;
    }

    baru->id_tanaman = id_tanaman;
    strncpy(baru->nama_tanaman, nama_tanaman, sizeof(baru->nama_tanaman) - 1);
    baru->nama_tanaman[sizeof(baru->nama_tanaman) - 1] = '\0';

    strncpy(baru->sumber, sumber, sizeof(baru->sumber) - 1);
    baru->sumber[sizeof(baru->sumber) - 1] = '\0';

    baru->stok_lama = stok_lama;
    baru->perubahan = stok_baru - stok_lama;
    baru->stok_baru = stok_baru;
    baru->next = headLogStok;
    headLogStok = baru;

    return;
}

// Function insertLogStokNode untuk memuat riwayat perubahan stok dari file (append ke tail agar urutan tetap terjaga)
void insertLogStokNode(NodeLogStok data) {
    NodeLogStok *baru = (NodeLogStok*) malloc(sizeof(NodeLogStok));
    if (baru == NULL) {
        printf("\nERROR: Gagal mengalokasikan memori untuk log stok!\n");
        return;
    }

    *baru = data;
    baru->next = NULL;

    if (headLogStok == NULL) {
        headLogStok = baru;
    } else {
        NodeLogStok *curr = headLogStok;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }
}

// Function simpanKeFileRiwayat untuk menyimpan semua riwayat perubahan stok ke dalam file
void simpanKeFileRiwayat(FILE *fp) {
    NodeLogStok *curr = headLogStok;
    while (curr != NULL) {
        fprintf(fp, "%d|%s|%s|%.2f|%.2f|%.2f\n",
                curr->id_tanaman,
                curr->nama_tanaman,
                curr->sumber,
                curr->stok_lama,
                curr->perubahan,
                curr->stok_baru);
        curr = curr->next;
    }
}

// Function freeLogStok untuk membebaskan seluruh memori DMA pada linked list headLogStok
void freeLogStok(void) {
    NodeLogStok *curr = headLogStok;
    while (curr != NULL) {
        NodeLogStok *temp = curr;
        curr = curr->next;
        free(temp);
    }
    headLogStok = NULL;
}


// =========================================================================
// 3b. HELPER VALIDASI RELASI & INPUT UBAH DATA
// =========================================================================

// Function tanamanMemilikiRelasi untuk menghitung catatan lain yang memakai id_tanaman (F03).
// Pointer keluaran boleh NULL jika rinciannya tidak dibutuhkan. Return: total catatan terkait.
int tanamanMemilikiRelasi(int id_tanaman, int *jumlahPanen, int *jumlahBiaya, int *jumlahPenjualan, int *jumlahDistribusi) {
    int panen = 0, biaya = 0, penjualan = 0, distribusi = 0;

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        for (NodePanen *curr = hashTablePanen[i]; curr != NULL; curr = curr->next) {
            if (curr->data.id_tanaman == id_tanaman) {
                panen++;
            }
        }
    }
    for (NodeBiaya *curr = headBiaya; curr != NULL; curr = curr->next) {
        if (curr->data.id_tanaman == id_tanaman) {
            biaya++;
        }
    }
    for (NodePenjualan *curr = headPenjualan; curr != NULL; curr = curr->next) {
        if (curr->data.id_tanaman == id_tanaman) {
            penjualan++;
        }
    }
    for (NodeDistribusi *curr = headDistribusi; curr != NULL; curr = curr->next) {
        if (curr->data.id_tanaman == id_tanaman) {
            distribusi++;
        }
    }

    if (jumlahPanen != NULL) *jumlahPanen = panen;
    if (jumlahBiaya != NULL) *jumlahBiaya = biaya;
    if (jumlahPenjualan != NULL) *jumlahPenjualan = penjualan;
    if (jumlahDistribusi != NULL) *jumlahDistribusi = distribusi;
    return panen + biaya + penjualan + distribusi;
}

// Function ubahTeks: baca teks baru; jika hanya Enter, nilai lama dipertahankan
static void ubahTeks(const char *prompt, char *tujuan, size_t ukuran) {
    char tmp[64];
    if (ukuran > sizeof(tmp)) {
        ukuran = sizeof(tmp);
    }
    if (inputTeks(prompt, tmp, ukuran)) {
        strcpy(tujuan, tmp);
    }
}

// Function ubahAngka: baca angka baru (>= 0); jika hanya Enter, nilai lama dipertahankan.
// Return: 1 jika sukses/dipertahankan, 0 jika input tidak valid
static int ubahAngka(const char *prompt, float *nilai) {
    char buf[64], *akhir;
    if (!bacaBarisInput(prompt, buf, sizeof(buf)) || buf[0] == '\0') {
        return 1;
    }
    double v = strtod(buf, &akhir);
    if (akhir == buf || *akhir != '\0' || v < 0 || v > 1e9) {
        return 0;
    }
    *nilai = (float)v;
    return 1;
}

// Function cocokNama: pencarian substring tanpa membedakan huruf besar/kecil
static int cocokNama(const char *nama, const char *kata) {
    size_t n = strlen(nama), k = strlen(kata);
    if (k == 0 || k > n) {
        return 0;
    }
    for (size_t i = 0; i + k <= n; i++) {
        size_t j = 0;
        while (j < k && tolower((unsigned char)nama[i + j]) == tolower((unsigned char)kata[j])) {
            j++;
        }
        if (j == k) {
            return 1;
        }
    }
    return 0;
}


/* MENU 2 (Kelola Data Tanaman): Awal*/
/* FITUR 1: Awal, Tampilkan daftar tanaman (ID, Nama, Kategori, Satuan, Harga Jual, Stok) */
void tampilkanDaftarTanaman() {
    int adaData = 0;
    printf("\n==================================== Daftar Tanaman =====================================\n");
    printf("%-6s | %-20s | %-15s | %-8s | %-14s | %-10s\n",
           "ID", "Nama Tanaman", "Kategori", "Satuan", "Harga Jual", "Stok");
    printf("-----------------------------------------------------------------------------------------\n");

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            printf("%-6d | %-20s | %-15s | %-8s | Rp %-11.0f | %-10.2f\n", 
                   curr->data.id, curr->data.nama, curr->data.kategori, curr->data.satuan, curr->data.harga_jual, curr->data.stok);
            adaData = 1;
            curr = curr->next;
        }
    }

    if (!adaData) {
        printf("Belum ada data tanaman yang tersimpan\n");
    }
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tambah data tanaman (Meminta user memasukkan ID, Nama, Kategori, Satuan, Harga Jual, Stok) */
void tambahDataTanaman() {
    Tanaman tanamanBaru;
    memset(&tanamanBaru, 0, sizeof(tanamanBaru));

    printf("\n===== Tambah Data Tanaman =====\n");
    if (inputAngkaBulat("Masukkan ID tanaman        : ", &tanamanBaru.id) != 1 || tanamanBaru.id <= 0) {
        printf("\nID tanaman harus berupa bilangan bulat positif.\n");
        return;
    }
    if (cariTanamanById(tanamanBaru.id) != NULL) {
        printf("\nID tanaman telah digunakan. Gunakan ID lain\n");
        return;
    }

    if (!inputTeks("Masukkan nama tanaman      : ", tanamanBaru.nama, sizeof(tanamanBaru.nama))) {
        printf("\nNama tanaman tidak boleh kosong.\n");
        return;
    }
    if (!inputTeks("Masukkan kategori tanaman  : ", tanamanBaru.kategori, sizeof(tanamanBaru.kategori))) {
        printf("\nKategori tanaman tidak boleh kosong.\n");
        return;
    }
    if (!inputTeks("Masukkan satuan tanaman    : ", tanamanBaru.satuan, sizeof(tanamanBaru.satuan))) {
        printf("\nSatuan tanaman tidak boleh kosong.\n");
        return;
    }
    if (inputAngkaDesimal("Masukkan harga jual tanaman: ", &tanamanBaru.harga_jual) != 1 || tanamanBaru.harga_jual < 0) {
        printf("\nHarga jual harus berupa angka dan tidak boleh negatif\n");
        return;
    }
    if (inputAngkaDesimal("Masukkan stok awal tanaman  : ", &tanamanBaru.stok) != 1 || tanamanBaru.stok < 0) {
        printf("\nStok harus berupa angka dan tidak boleh negatif\n");
        return;
    }

    insertTanamanNode(tanamanBaru);
    catatPerubahanStok(tanamanBaru.id, tanamanBaru.nama, "Tambah Tanaman", 0.0f, tanamanBaru.stok);

    char deskripsi[100];
    snprintf(deskripsi, sizeof(deskripsi), "Tambah tanaman #%d (%.40s)", tanamanBaru.id, tanamanBaru.nama);
    pushRiwayat(AKSI_TAMBAH_TANAMAN, tanamanBaru.id, tanamanBaru.stok, deskripsi);

    printf("\nPenambahan data tanaman berhasil!\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Ubah data tanaman (Masukkan ID tanaman, lalu bisa ubah ID, Nama, Kategori, Satuan, Harga Jual, Stok) */
void ubahDataTanaman() {
    int id_tanaman_lama, id_tanaman_baru;

    printf("\n===== Ubah Data Tanaman =====\n");
    if (inputAngkaBulat("Masukkan ID tanaman        : ", &id_tanaman_lama) != 1) {
        printf("\nID tanaman harus berupa bilangan bulat.\n");
        return;
    }
    NodeTanaman *nodeTanamanUbah = cariTanamanById(id_tanaman_lama);
    if (nodeTanamanUbah == NULL) {
        printf("\nID tanaman tidak ditemukan\n");
        return;
    }

    // Kerjakan pada salinan; node asli baru diubah setelah SEMUA input valid
    Tanaman dataTanamanUbah = nodeTanamanUbah->data;
    printf("\nData tanaman saat ini:\n");
    printf("ID: %d | Nama: %s | Kategori: %s | Satuan: %s | Harga Jual: %.0f | Stok: %.2f\n",
           dataTanamanUbah.id, dataTanamanUbah.nama, dataTanamanUbah.kategori, dataTanamanUbah.satuan, dataTanamanUbah.harga_jual, dataTanamanUbah.stok);
    printf("(Tekan Enter pada isian untuk mempertahankan nilai lama)\n");

    char bufId[32];
    id_tanaman_baru = id_tanaman_lama;
    bacaBarisInput("Ubah ID tanaman        : ", bufId, sizeof(bufId));
    if (bufId[0] != '\0') {
        char *akhir;
        long v = strtol(bufId, &akhir, 10);
        if (*akhir != '\0' || v <= 0 || v > 2147483647L) {
            printf("\nID tanaman harus berupa bilangan bulat positif. Perubahan dibatalkan.\n");
            return;
        }
        id_tanaman_baru = (int)v;
    }
    if (id_tanaman_baru != id_tanaman_lama) {
        if (cariTanamanById(id_tanaman_baru) != NULL) {
            printf("\nID tanaman telah digunakan tanaman lain. Gunakan ID lain\n");
            return;
        }
        // F03: ID dipakai catatan lain sebagai relasi, jadi tidak boleh diganti
        if (tanamanMemilikiRelasi(id_tanaman_lama, NULL, NULL, NULL, NULL) > 0) {
            printf("\nID tidak dapat diubah karena sudah dipakai oleh catatan panen/biaya/penjualan/distribusi.\n");
            return;
        }
    }
    dataTanamanUbah.id = id_tanaman_baru;

    ubahTeks("Ubah nama tanaman      : ", dataTanamanUbah.nama, sizeof(dataTanamanUbah.nama));
    ubahTeks("Ubah kategori tanaman  : ", dataTanamanUbah.kategori, sizeof(dataTanamanUbah.kategori));
    ubahTeks("Ubah satuan tanaman    : ", dataTanamanUbah.satuan, sizeof(dataTanamanUbah.satuan));

    if (!ubahAngka("Ubah harga jual tanaman: ", &dataTanamanUbah.harga_jual)) {
        printf("\nHarga jual harus berupa angka tidak negatif. Perubahan dibatalkan.\n");
        return;
    }

    float stokTanamanLama = dataTanamanUbah.stok;
    if (!ubahAngka("Ubah stok tanaman      : ", &dataTanamanUbah.stok)) {
        printf("\nStok harus berupa angka tidak negatif. Perubahan dibatalkan.\n");
        return;
    }

    if (id_tanaman_baru != id_tanaman_lama) {
        hapusTanamanById(id_tanaman_lama);
        insertTanamanNode(dataTanamanUbah);
    } else {
        nodeTanamanUbah->data = dataTanamanUbah;
    }

    catatPerubahanStok(dataTanamanUbah.id, dataTanamanUbah.nama, "Edit Data (Menu 2)", stokTanamanLama, dataTanamanUbah.stok);

    printf("\nPerubahan data tanaman berhasil disimpan!\n");
    return;
}
/* FITUR 3: Akhir */


/* FITUR 4: Awal, Hapus data tanaman (Meminta user memasukkan ID tanaman yang mau dihapus, lalu hapus node dari doubly linked lists) */
void hapusDataTanaman() {
    int id_tanaman;

    printf("\n===== Hapus Data Tanaman =====\n");
    if (inputAngkaBulat("Masukkan ID tanaman        : ", &id_tanaman) != 1) {
        printf("\nID tanaman harus berupa bilangan bulat.\n");
        return;
    }
    NodeTanaman *nodeTanamanHapus = cariTanamanById(id_tanaman);
    if (nodeTanamanHapus == NULL) {
        printf("\nID tanaman tidak ditemukan. Hapus tanaman dibatalkan.\n");
        return;
    }

    Tanaman dataTanamanHapus = nodeTanamanHapus->data;
    printf("\nData tanaman saat ini:\n");
    printf("ID: %d | Nama: %s | Kategori: %s | Satuan: %s | Harga Jual: %.0f | Stok: %.2f\n",
           dataTanamanHapus.id, dataTanamanHapus.nama, dataTanamanHapus.kategori, dataTanamanHapus.satuan, dataTanamanHapus.harga_jual, dataTanamanHapus.stok);

    // F03: validasi relasi - tanaman yang masih dipakai catatan lain tidak boleh dihapus
    int jPanen, jBiaya, jPenjualan, jDistribusi;
    if (tanamanMemilikiRelasi(id_tanaman, &jPanen, &jBiaya, &jPenjualan, &jDistribusi) > 0) {
        printf("\nTanaman TIDAK DAPAT dihapus karena masih dipakai oleh catatan lain:\n");
        printf("  Panen: %d | Biaya produksi: %d | Penjualan: %d | Distribusi: %d\n", jPanen, jBiaya, jPenjualan, jDistribusi);
        return;
    }

    if (inputKonfirmasi("Yakin ingin hapus data tanaman? (y/n): ")) {
        if (dataTanamanHapus.stok > 0) {
            catatPerubahanStok(dataTanamanHapus.id, dataTanamanHapus.nama, "Hapus Tanaman", dataTanamanHapus.stok, 0.0f);
        }
        hapusTanamanById(id_tanaman);
        printf("Penghapusan data tanaman berhasil!\n");
    } else {
        printf("Penghapusan data dibatalkan.\n");
    }

    return;
}
/* FITUR 4: Akhir */


/* FITUR 5: Awal, Cari data tanaman (Meminta user memasukkan ID tanaman yang mau dicari, lalu tampilkan hasilnya) */
void cariDataTanaman() {
    int pilihan;

    printf("\n===== Cari Data Tanaman =====\n");
    printf("1. Cari berdasarkan ID\n2. Cari berdasarkan nama\n");
    if (inputAngkaBulat("Pilihan Anda: ", &pilihan) != 1 || (pilihan != 1 && pilihan != 2)) {
        printf("\nPilihan tidak valid.\n");
        return;
    }

    if (pilihan == 1) {
        int id_tanaman;
        if (inputAngkaBulat("Masukkan ID tanaman        : ", &id_tanaman) != 1) {
            printf("\nID tanaman harus berupa bilangan bulat.\n");
            return;
        }
        NodeTanaman *nodeTanamanCari = cariTanamanById(id_tanaman);
        if (nodeTanamanCari == NULL) {
            printf("\nID tanaman tidak ditemukan.\n");
            return;
        }

        Tanaman dataTanamanCari = nodeTanamanCari->data;
        printf("\nData tanaman:\n");
        printf("ID: %d | Nama: %s | Kategori: %s | Satuan: %s | Harga Jual: %.0f | Stok: %.2f\n",
               dataTanamanCari.id, dataTanamanCari.nama, dataTanamanCari.kategori, dataTanamanCari.satuan, dataTanamanCari.harga_jual, dataTanamanCari.stok);
    } else {
        char kata[50];
        if (!inputTeks("Masukkan nama/sebagian nama : ", kata, sizeof(kata))) {
            printf("\nKata kunci tidak boleh kosong.\n");
            return;
        }
        int ditemukan = 0;
        printf("\nHasil pencarian \"%s\":\n", kata);
        for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
            for (NodeTanaman *curr = hashTableTanaman[i]; curr != NULL; curr = curr->next) {
                if (cocokNama(curr->data.nama, kata)) {
                    printf("ID: %d | Nama: %s | Kategori: %s | Satuan: %s | Harga Jual: %.0f | Stok: %.2f\n",
                           curr->data.id, curr->data.nama, curr->data.kategori, curr->data.satuan, curr->data.harga_jual, curr->data.stok);
                    ditemukan++;
                }
            }
        }
        if (!ditemukan) {
            printf("Tidak ada tanaman yang cocok.\n");
        }
    }
    return;
}
/* FITUR 5: Akhir */

/* Tampilan MENU 2 */
void menu2KelolaTanaman() {
    int opsi;
    do {
        printf("\n========== Kelola Data Tanaman ==========\n");
        printf("Ketik angka 0 - 5 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Tampilkan daftar tanaman\n");
        printf("2. Tambahkan data tanaman\n");
        printf("3. Ubah data tanaman\n");
        printf("4. Hapus data tanaman\n");
        printf("5. Cari data tanaman\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;      // EOF: keluar dari submenu
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tampilkanDaftarTanaman();
                break;
            case 2:
                tambahDataTanaman();
                break;
            case 3:
                ubahDataTanaman();
                break;
            case 4:
                hapusDataTanaman();
                break;
            case 5:
                cariDataTanaman();
                break;
            case 0:
                printf("Kembali ke menu utama...\n");
                break;
            default:
                printf("Pilihan tidak valid! Silakan masukkan angka 0 - 5.\n");
                break;
        }
    } while (opsi != 0);
    return;
}
/* MENU 2: Akhir*/


/* MENU 3 (Pencatatan Hasil Panen): Awal */
/* FITUR 1: Awal, Menambah hasil panen (meminta ID tanaman, tanggal panen, jumlah hasil panen, kualitas, dan lokasi). Lalu perbarui stok tanaman yang dipanen */
void tambahHasilPanen() {
    int id_tanaman;
    DataPanen dataPanenBaru;
    memset(&dataPanenBaru, 0, sizeof(dataPanenBaru));
    dataPanenBaru.id_panen = id_panen_terakhir;

    printf("\n======= Tambah Hasil Panen =======\n");
    if (inputAngkaBulat("Masukkan ID tanaman                : ", &id_tanaman) != 1) {
        printf("\nID tanaman harus berupa bilangan bulat.\n");
        return;
    }

    NodeTanaman *nodeTanamanCari = cariTanamanById(id_tanaman);
    if (nodeTanamanCari == NULL) {
        printf("\nID tanaman tidak ditemukan.\n");
        return;
    }
    dataPanenBaru.id_tanaman = nodeTanamanCari->data.id;

    if (!inputTanggal("Masukkan tanggal panen (DD-MM-YYYY): ", dataPanenBaru.tanggal)) {
        return;
    }
    if (inputAngkaDesimal("Masukkan jumlah hasil panen (angka): ", &dataPanenBaru.jumlah_panen) != 1 || dataPanenBaru.jumlah_panen <= 0) {
        printf("\nJumlah hasil panen harus berupa angka lebih besar dari nol.\n");
        return;
    }

    // Kualitas & lokasi opsional (F04); "-" dipakai agar kolom file tidak kosong
    if (!inputTeks("Masukkan kualitas panen (opsional)  : ", dataPanenBaru.kualitas, sizeof(dataPanenBaru.kualitas))) {
        strcpy(dataPanenBaru.kualitas, "-");
    }
    if (!inputTeks("Masukkan lokasi panen (opsional)    : ", dataPanenBaru.lokasi, sizeof(dataPanenBaru.lokasi))) {
        strcpy(dataPanenBaru.lokasi, "-");
    }

    insertPanenNode(dataPanenBaru);

    float stokLama = nodeTanamanCari->data.stok;
    nodeTanamanCari->data.stok += dataPanenBaru.jumlah_panen;
    catatPerubahanStok(nodeTanamanCari->data.id, nodeTanamanCari->data.nama, "Input Panen", stokLama, nodeTanamanCari->data.stok);

    char deskripsi[100];
    snprintf(deskripsi, sizeof(deskripsi), "Panen #%d: %.2f %s %s (%s)",
             dataPanenBaru.id_panen, dataPanenBaru.jumlah_panen, nodeTanamanCari->data.satuan,
             nodeTanamanCari->data.nama, dataPanenBaru.tanggal);
    pushRiwayat(AKSI_TAMBAH_PANEN, dataPanenBaru.id_panen, stokLama, deskripsi);

    printf("\nPenambahan data panen berhasil!\n");
    printf("Stok %s saat ini: %.2f %s\n", nodeTanamanCari->data.nama, nodeTanamanCari->data.stok, nodeTanamanCari->data.satuan);
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tampilkan riwayat panen (tampilkan semua data panen dari ID panen, ID tanaman, tanggal panen, jumlah hasil panen, kualitas, dan lokasi) */
void tampilkanRiwayatPanen() {
    int adaData = 0;
    printf("\n======================================== Riwayat Panen =========================================\n");
    printf("%-8s | %-10s | %-13s | %-12s | %-15s | %-23s\n",
           "ID Panen", "ID Tanaman", "Tanggal Panen", "Jumlah Panen", "Kualitas", "Lokasi");
    printf("------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < TABLE_SIZE_PANEN; i++) {
        NodePanen *curr = hashTablePanen[i];
        while (curr != NULL) {
            printf("%-8d | %-10d | %-13s | %-12.2f | %-15s | %-23s\n",
                   curr->data.id_panen,
                   curr->data.id_tanaman,
                   curr->data.tanggal,
                   curr->data.jumlah_panen,
                   curr->data.kualitas,
                   curr->data.lokasi);
            adaData = 1;
            curr = curr->next;
        }
    }

    if (!adaData) {
        printf("Belum ada data riwayat panen yang tersimpan.\n");
    }
    printf("================================================================================================\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Rekapitulasi panen setiap berdasarkan periode/ komoditas */
void rekapitulasiPanen() {
    int pilihan;
    printf("\n======= Rekapitulasi Hasil Panen =======\n");
    printf("1. Rekapitulasi per Komoditas (Tanaman)\n");
    printf("2. Rekapitulasi per Periode (Bulan-Tahun)\n");
    if (inputAngkaBulat("Pilihan Anda: ", &pilihan) != 1) {
        printf("\nInput tidak valid.\n");
        return;
    }

    if (pilihan == 1) {
        int adaKomoditas = 0;
        printf("\n======================== Rekapitulasi Panen per Komoditas ========================\n");
        printf("%-8s | %-20s | %-12s | %-15s | %-10s\n",
               "ID", "Nama Komoditas", "Frekuensi", "Total Panen", "Satuan");
        printf("----------------------------------------------------------------------------------\n");

        for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
            NodeTanaman *currTanaman = hashTableTanaman[i];
            while (currTanaman != NULL) {
                adaKomoditas = 1;
                int frekuensi = 0;
                float totalPanen = 0.0f;

                for (int j = 0; j < TABLE_SIZE_PANEN; j++) {
                    NodePanen *currPanen = hashTablePanen[j];
                    while (currPanen != NULL) {
                        if (currPanen->data.id_tanaman == currTanaman->data.id) {
                            frekuensi++;
                            totalPanen += currPanen->data.jumlah_panen;
                        }
                        currPanen = currPanen->next;
                    }
                }
                printf("%-8d | %-20s | %-12d | %-15.2f | %-10s\n",
                       currTanaman->data.id, currTanaman->data.nama, frekuensi, totalPanen, currTanaman->data.satuan);
                currTanaman = currTanaman->next;
            }
        }
        if (!adaKomoditas) {
            printf("Belum ada data komoditas tanaman yang tersimpan.\n");
        }
        printf("==================================================================================\n");
    } else if (pilihan == 2) {
        char periodeTarget[32];
        bacaBarisInput("\nMasukkan periode bulan-tahun (MM-YYYY): ", periodeTarget, sizeof(periodeTarget));
        // Validasi format MM-YYYY (bulan 01-12)
        int bulanInput = (strlen(periodeTarget) == 7) ? atoi(periodeTarget) : 0;
        if (strlen(periodeTarget) != 7 || periodeTarget[2] != '-' || bulanInput < 1 || bulanInput > 12 ||
            !isdigit((unsigned char)periodeTarget[3]) || !isdigit((unsigned char)periodeTarget[4]) ||
            !isdigit((unsigned char)periodeTarget[5]) || !isdigit((unsigned char)periodeTarget[6])) {
            printf("\nFormat periode harus MM-YYYY, contoh 11-2026.\n");
            return;
        }

        int adaData = 0;
        int totalFrekuensi = 0;
        float totalSemuaPanen = 0.0f;

        printf("\n==================== Rekapitulasi Panen Periode %s ====================\n", periodeTarget);
        printf("%-8s | %-20s | %-12s | %-15s | %-10s\n",
               "ID", "Nama Komoditas", "Frekuensi", "Total Panen", "Satuan");
        printf("----------------------------------------------------------------------------\n");

        for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
            NodeTanaman *currTanaman = hashTableTanaman[i];
            while (currTanaman != NULL) {
                int frekuensi = 0;
                float totalPanen = 0.0f;

                for (int j = 0; j < TABLE_SIZE_PANEN; j++) {
                    NodePanen *currPanen = hashTablePanen[j];
                    while (currPanen != NULL) {
                        if (currPanen->data.id_tanaman == currTanaman->data.id &&
                            strlen(currPanen->data.tanggal) >= 10 &&
                            strcmp(&currPanen->data.tanggal[3], periodeTarget) == 0) {
                            frekuensi++;
                            totalPanen += currPanen->data.jumlah_panen;
                        }
                        currPanen = currPanen->next;
                    }
                }

                if (frekuensi > 0) {
                    printf("%-8d | %-20s | %-12d | %-15.2f | %-10s\n",
                           currTanaman->data.id, currTanaman->data.nama, frekuensi, totalPanen, currTanaman->data.satuan);
                    adaData = 1;
                    totalFrekuensi += frekuensi;
                    totalSemuaPanen += totalPanen;
                }

                currTanaman = currTanaman->next;
            }
        }

        if (!adaData) {
            printf("Tidak ada catatan panen pada periode %s.\n", periodeTarget);
        } else {
            printf("----------------------------------------------------------------------------\n");
            printf("Total Frekuensi Panen: %d kali | Total Volume Panen: %.2f\n", totalFrekuensi, totalSemuaPanen);
        }
        printf("============================================================================\n");
    } else {
        printf("\nPilihan tidak valid\n");
    }
    return;
}
/* FITUR 3: Akhir */


/* Tampilan MENU 3 */
void menu3PencatatanHasilPanen() {
    int opsi;
    do {
        printf("\n========== Pencatatan Hasil Panen ==========\n");
        printf("Ketik angka 0 - 3 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Tambahkan hasil panen\n");
        printf("2. Tampilkan riwayat panen\n");
        printf("3. Rekapitulasi hasil panen\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;      // EOF: keluar dari submenu
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tambahHasilPanen();
                break;
            case 2:
                tampilkanRiwayatPanen();
                break;
            case 3:
                rekapitulasiPanen();
                break;
            case 0:
                printf("\nKembali ke menu utama...\n");
                break;
            default:
                printf("\nPilihan tidak valid! Silakan masukkan angka 0 - 3.\n");
                break;
        }
    } while (opsi != 0);
    return;
}
/* MENU 3: Akhir*/


/* MENU 4: (Pengelolaan Persediaan): Awal */
/* FITUR 1: Awal, Tampilkan stok */
void tampilkanStok() {
    int adaData = 0;
    printf("\n====================================== Daftar Stok ======================================\n");
    printf("%-6s | %-20s | %-15s | %-8s | %-14s | %-10s\n",
           "ID", "Nama Tanaman", "Kategori", "Satuan", "Harga Jual", "Stok");
    printf("-----------------------------------------------------------------------------------------\n");

    float totalStok = 0, stokKomoditasTerbanyak = -1.0f;
    char komoditasTerbanyak[50] = "-", satuanKomoditasTerbanyak[15];

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            printf("%-6d | %-20s | %-15s | %-8s | Rp %-11.0f | %-10.2f\n", 
                   curr->data.id, curr->data.nama, curr->data.kategori, curr->data.satuan, curr->data.harga_jual, curr->data.stok);
            adaData = 1;
            totalStok += curr->data.stok;

            if (stokKomoditasTerbanyak <= curr->data.stok) {
                strcpy(komoditasTerbanyak, curr->data.nama);
                strcpy(satuanKomoditasTerbanyak, curr->data.satuan);
                stokKomoditasTerbanyak = curr->data.stok;
            }
            curr = curr->next;
        }
    }

    if (!adaData) {
        printf("Tidak ada data stok tanaman.\n");
    } else {
        printf("-----------------------------------------------------------------------------------------\n");
        printf("Total Seluruh Stok: %.2f | Komoditas terbanyak: %s (%.2f %s)\n",
               totalStok, komoditasTerbanyak, stokKomoditasTerbanyak, satuanKomoditasTerbanyak);
    }
    printf("=========================================================================================\n");
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Cari stok komoditas */
void cariStok() {
    int id_tanaman;

    printf("\n===== Cari Stok =====\n");
    if (inputAngkaBulat("Masukkan ID tanaman        : ", &id_tanaman) != 1) {
        printf("\nID tanaman harus berupa bilangan bulat.\n");
        return;
    }
    NodeTanaman *nodeTanamanCekStok = cariTanamanById(id_tanaman);
    if (nodeTanamanCekStok == NULL) {
        printf("\nID tanaman tidak ditemukan\n");
        return;
    }

    printf("\n=================================== Data Stok Tanaman ====================================\n");
    printf("%-6s | %-20s | %-15s | %-8s | %-14s | %-10s\n",
           "ID", "Nama Tanaman", "Kategori", "Satuan", "Harga Jual", "Stok");
    printf("-----------------------------------------------------------------------------------------\n");
    printf("%-6d | %-20s | %-15s | %-8s | Rp %-11.0f | %-10.2f\n", 
           nodeTanamanCekStok->data.id, nodeTanamanCekStok->data.nama, nodeTanamanCekStok->data.kategori, nodeTanamanCekStok->data.satuan, nodeTanamanCekStok->data.harga_jual, nodeTanamanCekStok->data.stok);
    if (nodeTanamanCekStok->data.stok == 0) {
        printf("CATATAN: Stok HABIS\n");
    } else {
        printf("CATATAN: Stok TERSEDIA\n");
    }
    printf("=========================================================================================\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Periksa stok minimum (minta user batas minimum stok, lalu cetak semua data tanaman yang kurang dari batas minimum) */
void periksaStokMinimum() {
    int adaData = 0, totalMenipis = 0, totalHabis = 0;
    float batasMinimum = 0;

    printf("\n===== Periksa Stok Minimum =====\n");
    if (inputAngkaDesimal("Masukkan batas stok minimum: ", &batasMinimum) != 1 || batasMinimum < 0) {
        printf("\nBatas stok minimum harus berupa angka dan tidak bisa negatif.\n");
        return;
    }

    printf("\n================================= Daftar Stok di Bawah Batas Minimum ==================================\n");
    printf("%-6s | %-20s | %-15s | %-8s | %-14s | %-10s | %-12s\n",
           "ID", "Nama Tanaman", "Kategori", "Satuan", "Harga Jual", "Stok", "Status");
    printf("-------------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            if (curr->data.stok < batasMinimum) {
                adaData = 1;
                printf("%-6d | %-20s | %-15s | %-8s | Rp %-11.0f | %-10.2f | %-12s\n", 
                       curr->data.id, curr->data.nama, curr->data.kategori, curr->data.satuan, curr->data.harga_jual, curr->data.stok, ((curr->data.stok == 0) ? "HABIS" : "MENIPIS"));
                (curr->data.stok == 0) ? totalHabis++ : totalMenipis++;
            }
            curr = curr->next;
        }
    }
    printf("-------------------------------------------------------------------------------------------------------\n");

    if (adaData == 1) {
        printf("Total komoditas yang habis  : %d\n", totalHabis);
        printf("Total komoditas yang menipis: %d\n", totalMenipis);
    } else {
        printf("Semua stok komoditas di atas batas minimal\n");
    }
    printf("=======================================================================================================\n");
    return;
}
/* FITUR 3: Akhir */


/* FITUR 4: Awal, Riwayat perubahan stok */
void riwayatPerubahanStok() {
    printf("\n======================================= Riwayat Perubahan Stok ========================================\n");
    printf("%-6s | %-20s | %-20s | %-12s | %-12s | %-12s\n",
           "ID", "Nama Tanaman", "Sumber Perubahan", "Stok Awal", "Perubahan", "Stok Akhir");
    printf("-------------------------------------------------------------------------------------------------------\n");

    if (headLogStok == NULL) {
        printf("Belum ada riwayat perubahan stok.\n");
        printf("=======================================================================================================\n");
        return;
    }

    NodeLogStok *curr = headLogStok;
    while (curr != NULL) {
        printf("%-6d | %-20s | %-20s | %-12.2f | %+-12.2f | %-12.2f\n",
               curr->id_tanaman, curr->nama_tanaman, curr->sumber, curr->stok_lama, curr->perubahan, curr->stok_baru);
        curr = curr->next;
    }
    printf("=======================================================================================================\n");
    return;
}
/* FITUR 4: Akhir */


/* Tampilan MENU 4 */
void menu4PengelolaanPersediaan() {
    int opsi;
    do {
        printf("\n========= Pengelolaan Persediaan =========\n");
        printf("Ketik angka 0 - 4 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Tampilkan stok\n");
        printf("2. Cari stok komoditas\n");
        printf("3. Periksa stok minimum\n");
        printf("4. Riwayat perubahan stok\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;      // EOF: keluar dari submenu
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tampilkanStok();
                break;
            case 2:
                cariStok();
                break;
            case 3:
                periksaStokMinimum();
                break;
            case 4:
                riwayatPerubahanStok();
                break;
            case 0:
                printf("\nKembali ke menu utama...\n");
                break;
            default:
                printf("\nPilihan tidak valid! Silakan masukkan angka 0 - 4.\n");
                break;
        }
    } while (opsi != 0);
    return;
}
/* MENU 4: Akhir */