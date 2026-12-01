#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../include/models.h"
#include "../include/tanaman.h"
#include "../include/transaksi.h"

int id_transaksi_terakhir = 1;
int id_biaya_terakhir = 1;
int id_distribusi_terakhir = 1;

#define JUMLAH_JENIS_BIAYA_TRX 4

static const char *NAMA_JENIS_BIAYA[JUMLAH_JENIS_BIAYA_TRX] = {"Bibit", "Pupuk", "Tenaga Kerja", "Lainnya"};
static const char *STATUS_DISTRIBUSI[3] = {"Diproses", "Dalam Perjalanan", "Terkirim"};

// =========================================================================
// 0. HELPER INPUT & FORMAT (static, hanya dipakai di transaksi.c)
// =========================================================================

// Function teksRupiah untuk mengubah angka menjadi teks "Rp 1.200.000" (8 buffer bergilir)
static const char *teksRupiah(double nilai) {
    static char buf[8][40];
    static int idx = 0;
    char *out = buf[idx];
    idx = (idx + 1) % 8;

    long long n = (long long)(nilai < 0 ? nilai - 0.5 : nilai + 0.5);
    int negatif = (n < 0), j = 0;
    if (negatif) {
        n = -n;
    }

    char angka[32];
    snprintf(angka, sizeof(angka), "%lld", n);
    int len = (int)strlen(angka);

    out[j++] = 'R'; out[j++] = 'p'; out[j++] = ' ';
    if (negatif) {
        out[j++] = '-';
    }
    for (int i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            out[j++] = '.';
        }
        out[j++] = angka[i];
    }
    out[j] = '\0';
    return out;
}

// Function bacaBarisInput untuk membaca satu baris (fgets). Return: 1 berhasil, 0 jika EOF
static int bacaBarisInput(const char *prompt, char *buf, size_t ukuran) {
    printf("%s", prompt);
    if (fgets(buf, (int)ukuran, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    if (strchr(buf, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

// Function inputAngkaBulat. Return: 1 valid, 0 tidak valid, -1 input berakhir (EOF)
static int inputAngkaBulat(const char *prompt, int *hasil) {
    char buf[64], *akhir;
    if (!bacaBarisInput(prompt, buf, sizeof(buf))) {
        return -1;
    }
    long v = strtol(buf, &akhir, 10);
    if (akhir == buf || *akhir != '\0') {
        return 0;
    }
    *hasil = (int)v;
    return 1;
}

// Function inputAngkaDesimal. Return: 1 valid, 0 tidak valid, -1 input berakhir (EOF)
static int inputAngkaDesimal(const char *prompt, float *hasil) {
    char buf[64], *akhir;
    if (!bacaBarisInput(prompt, buf, sizeof(buf))) {
        return -1;
    }
    double v = strtod(buf, &akhir);
    if (akhir == buf || *akhir != '\0' || v != v || v > 1e9 || v < -1e9) {
        return 0;
    }
    *hasil = (float)v;
    return 1;
}

// Function inputTeks untuk membaca teks. Karakter '|' diganti '/' agar format file tidak rusak.
// Return: 1 jika terisi, 0 jika kosong/EOF
static int inputTeks(const char *prompt, char *buf, size_t ukuran) {
    if (!bacaBarisInput(prompt, buf, ukuran)) {
        return 0;
    }
    for (char *p = buf; *p; p++) {
        if (*p == '|') {
            *p = '/';
        }
    }
    return buf[0] != '\0';
}

// Function tanggalValid untuk memeriksa format DD-MM-YYYY dan kalender (termasuk tahun kabisat)
static int tanggalValid(const char *t) {
    if (strlen(t) != 10 || t[2] != '-' || t[5] != '-') {
        return 0;
    }
    for (int i = 0; i < 10; i++) {
        if (i != 2 && i != 5 && !isdigit((unsigned char)t[i])) {
            return 0;
        }
    }
    int d = atoi(t), m = atoi(t + 3), y = atoi(t + 6);
    int hari[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) {
        return 0;
    }
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) {
        hari[1] = 29;
    }
    return d <= hari[m - 1];
}

// Function inputTanggal. Return: 1 jika valid
static int inputTanggal(const char *prompt, char *out) {
    char buf[32];
    if (!bacaBarisInput(prompt, buf, sizeof(buf)) || !tanggalValid(buf)) {
        printf("\nFormat tanggal harus DD-MM-YYYY dan tanggal harus valid.\n");
        return 0;
    }
    strcpy(out, buf);
    return 1;
}

// Function pilihTanamanDariInput untuk meminta ID tanaman lalu mengembalikan node-nya (NULL jika tidak ada)
static NodeTanaman *pilihTanamanDariInput(void) {
    int id_tanaman;
    int hasilInput = inputAngkaBulat("Masukkan ID tanaman                : ", &id_tanaman);
    if (hasilInput != 1) {
        printf("\nInput ID tanaman tidak valid.\n");
        return NULL;
    }
    NodeTanaman *nodeTanamanCari = cariTanamanById(id_tanaman);
    if (nodeTanamanCari == NULL) {
        printf("\nID tanaman tidak ditemukan.\n");
    }
    return nodeTanamanCari;
}

// =========================================================================
// 1. DOUBLY LINKED LIST TRANSAKSI PENJUALAN (headPenjualan & tailPenjualan dari models.h)
// =========================================================================

// Function insertTransaksiNode untuk memasukkan data transaksi ke akhir doubly linked list (tail).
// Dipanggil oleh muatTransaksi() dan catatPenjualan().
void insertTransaksiNode(TransaksiPenjualan data) {
    NodePenjualan *baru = (NodePenjualan*) malloc(sizeof(NodePenjualan));
    if (baru == NULL) {
        printf("\nERROR: Gagal mengalokasikan memori untuk data transaksi penjualan!\n");
        return;
    }

    baru->data = data;
    baru->next = NULL;
    baru->prev = tailPenjualan;

    if (baru->data.id_transaksi >= id_transaksi_terakhir) {
        id_transaksi_terakhir = baru->data.id_transaksi + 1;
    }

    if (headPenjualan == NULL) {
        headPenjualan = baru;
    } else {
        tailPenjualan->next = baru;
    }
    tailPenjualan = baru;
    return;
}

// Function cariTransaksiById untuk mencari transaksi berdasarkan ID transaksi
NodePenjualan *cariTransaksiById(int id_transaksi) {
    NodePenjualan *curr = headPenjualan;

    while (curr != NULL) {
        if (curr->data.id_transaksi == id_transaksi) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

// Function hapusTransaksiById untuk menghapus transaksi (dipakai saat pembatalan/undo)
void hapusTransaksiById(int id_transaksi) {
    NodePenjualan *curr = cariTransaksiById(id_transaksi);
    if (curr == NULL) {
        return;
    }

    if (curr->prev != NULL) {
        curr->prev->next = curr->next;
    } else {
        headPenjualan = curr->next;
    }

    if (curr->next != NULL) {
        curr->next->prev = curr->prev;
    } else {
        tailPenjualan = curr->prev;
    }
    free(curr);
    return;
}

// Function simpanKeFileTransaksi untuk menyimpan semua transaksi ke file.
// Urutan kolom sama persis dengan sscanf di muatTransaksi():
// id_transaksi|id_tanaman|nama_pembeli|tanggal|jumlah|harga_satuan|total_penjualan
void simpanKeFileTransaksi(FILE *fp) {
    NodePenjualan *curr = headPenjualan;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|%s|%s|%.2f|%.2f|%.2f\n",
                curr->data.id_transaksi,
                curr->data.id_tanaman,
                curr->data.nama_pembeli,
                curr->data.tanggal,
                curr->data.jumlah,
                curr->data.harga_satuan,
                curr->data.total_penjualan);
        curr = curr->next;
    }
}

// Function freeHashTableTransaksi untuk membebaskan seluruh memori DMA pada linked list transaksi.
// (Nama mengikuti pemanggilan di bebaskanSemua() pada storage_undo.c)
void freeHashTableTransaksi(void) {
    NodePenjualan *curr = headPenjualan;
    while (curr != NULL) {
        NodePenjualan *temp = curr;
        curr = curr->next;
        free(temp);
    }
    headPenjualan = NULL;
    tailPenjualan = NULL;
    id_transaksi_terakhir = 1;
}

// =========================================================================
// 2. DOUBLY LINKED LIST BIAYA PRODUKSI (headBiaya & tailBiaya dari models.h)
// =========================================================================

// Function masukkanBiayaKeList (internal) untuk menyisipkan node biaya di akhir list (tail)
static void masukkanBiayaKeList(BiayaProduksi data) {
    NodeBiaya *baru = (NodeBiaya*) malloc(sizeof(NodeBiaya));
    if (baru == NULL) {
        printf("\nERROR: Gagal mengalokasikan memori untuk data biaya produksi!\n");
        return;
    }

    baru->data = data;
    baru->next = NULL;
    baru->prev = tailBiaya;

    if (baru->data.id_biaya >= id_biaya_terakhir) {
        id_biaya_terakhir = baru->data.id_biaya + 1;
    }

    if (headBiaya == NULL) {
        headBiaya = baru;
    } else {
        tailBiaya->next = baru;
    }
    tailBiaya = baru;
    return;
}

// Function insertBiayaNode: pintu masuk data biaya dari FILE (dipanggil muatBiaya()).
// muatBiaya() membaca kolom "nilai" dengan %f langsung ke &temp.nilai, sehingga union berisi
// bilangan float. Untuk jenis tenaga kerja, anggota yang benar adalah jumlah_hari_kerja (int),
// maka nilai float tersebut dikonversi dulu agar union konsisten dengan tag jenis.
void insertBiayaNode(BiayaProduksi data) {
    if ((int)data.jenis < BIAYA_BIBIT || (int)data.jenis > BIAYA_LAINNYA) {
        printf("\n[Info] Baris biaya dengan jenis tidak valid diabaikan.\n");
        return;
    }
    if (data.jenis == BIAYA_TENAGA_KERJA) {
        float hasilBacaFloat = data.nilai.jumlah_barang;      // anggota yang terakhir ditulis loader (%f)
        data.nilai.jumlah_hari_kerja = (int)(hasilBacaFloat + 0.5f);
    }
    masukkanBiayaKeList(data);
}

// Function cariBiayaById untuk mencari biaya berdasarkan ID biaya
NodeBiaya *cariBiayaById(int id_biaya) {
    NodeBiaya *curr = headBiaya;

    while (curr != NULL) {
        if (curr->data.id_biaya == id_biaya) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

// Function hapusBiayaById untuk menghapus data biaya berdasarkan ID biaya
void hapusBiayaById(int id_biaya) {
    NodeBiaya *curr = cariBiayaById(id_biaya);
    if (curr == NULL) {
        return;
    }

    if (curr->prev != NULL) {
        curr->prev->next = curr->next;
    } else {
        headBiaya = curr->next;
    }

    if (curr->next != NULL) {
        curr->next->prev = curr->prev;
    } else {
        tailBiaya = curr->prev;
    }
    free(curr);
    return;
}

// Function simpanKeFileBiaya untuk menyimpan semua biaya ke file.
// Urutan kolom sama persis dengan sscanf di muatBiaya():
// id_biaya|id_tanaman|jenis|nilai|nominal_rupiah|keterangan
// Kolom "nilai" hanya membaca anggota union yang aktif menurut tag jenis.
void simpanKeFileBiaya(FILE *fp) {
    NodeBiaya *curr = headBiaya;
    while (curr != NULL) {
        float nilai = 0.0f;
        switch (curr->data.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_PUPUK:
                nilai = curr->data.nilai.jumlah_barang;
                break;
            case BIAYA_TENAGA_KERJA:
                nilai = (float)curr->data.nilai.jumlah_hari_kerja;
                break;
            case BIAYA_LAINNYA:
                nilai = curr->data.nilai.biaya_rupiah;
                break;
        }
        fprintf(fp, "%d|%d|%d|%.2f|%.2f|%s\n",
                curr->data.id_biaya,
                curr->data.id_tanaman,
                (int)curr->data.jenis,
                nilai,
                curr->data.nominal_rupiah,
                curr->data.keterangan);
        curr = curr->next;
    }
}

// Function freeHashTableBiaya untuk membebaskan seluruh memori DMA pada linked list biaya.
// (Nama mengikuti pemanggilan di bebaskanSemua() pada storage_undo.c)
void freeHashTableBiaya(void) {
    NodeBiaya *curr = headBiaya;
    while (curr != NULL) {
        NodeBiaya *temp = curr;
        curr = curr->next;
        free(temp);
    }
    headBiaya = NULL;
    tailBiaya = NULL;
    id_biaya_terakhir = 1;
}

// =========================================================================
// 3. DOUBLY LINKED LIST DISTRIBUSI (headDistribusi & tailDistribusi dari models.h)
// =========================================================================

// Function insertDistribusiNode untuk memasukkan data distribusi ke akhir doubly linked list (tail)
void insertDistribusiNode(Distribusi data) {
    NodeDistribusi *baru = (NodeDistribusi*) malloc(sizeof(NodeDistribusi));
    if (baru == NULL) {
        printf("\nERROR: Gagal mengalokasikan memori untuk data distribusi!\n");
        return;
    }

    baru->data = data;
    baru->next = NULL;
    baru->prev = tailDistribusi;

    if (baru->data.id_distribusi >= id_distribusi_terakhir) {
        id_distribusi_terakhir = baru->data.id_distribusi + 1;
    }

    if (headDistribusi == NULL) {
        headDistribusi = baru;
    } else {
        tailDistribusi->next = baru;
    }
    tailDistribusi = baru;
    return;
}

// Function cariDistribusiById untuk mencari distribusi berdasarkan ID distribusi
NodeDistribusi *cariDistribusiById(int id_distribusi) {
    NodeDistribusi *curr = headDistribusi;

    while (curr != NULL) {
        if (curr->data.id_distribusi == id_distribusi) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

// Function hapusDistribusiById untuk menghapus distribusi berdasarkan ID distribusi
void hapusDistribusiById(int id_distribusi) {
    NodeDistribusi *curr = cariDistribusiById(id_distribusi);
    if (curr == NULL) {
        return;
    }

    if (curr->prev != NULL) {
        curr->prev->next = curr->next;
    } else {
        headDistribusi = curr->next;
    }

    if (curr->next != NULL) {
        curr->next->prev = curr->prev;
    } else {
        tailDistribusi = curr->prev;
    }
    free(curr);
    return;
}

// Function simpanKeFileDistribusi untuk menyimpan semua distribusi ke file.
// Urutan kolom sama persis dengan sscanf di muatDistribusi():
// id_distribusi|id_transaksi|id_tanaman|tujuan|penerima|tanggal_kirim|jumlah|biaya_distribusi|status
void simpanKeFileDistribusi(FILE *fp) {
    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        fprintf(fp, "%d|%d|%d|%s|%s|%s|%.2f|%.2f|%s\n",
                curr->data.id_distribusi,
                curr->data.id_transaksi,
                curr->data.id_tanaman,
                curr->data.tujuan,
                curr->data.penerima,
                curr->data.tanggal_kirim,
                curr->data.jumlah,
                curr->data.biaya_distribusi,
                curr->data.status);
        curr = curr->next;
    }
}

// Function freeHashTableDistribusi untuk membebaskan seluruh memori DMA pada linked list distribusi.
// (Nama mengikuti pemanggilan di bebaskanSemua() pada storage_undo.c)
void freeHashTableDistribusi(void) {
    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        NodeDistribusi *temp = curr;
        curr = curr->next;
        free(temp);
    }
    headDistribusi = NULL;
    tailDistribusi = NULL;
    id_distribusi_terakhir = 1;
}

// =========================================================================
// 4. FUNGSI PERHITUNGAN
// =========================================================================

// Function hitungTotalBiayaProduksi (F07): menjumlahkan seluruh nominal_rupiah milik satu tanaman
double hitungTotalBiayaProduksi(int id_tanaman) {
    double total = 0.0;
    NodeBiaya *curr = headBiaya;
    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total += curr->data.nominal_rupiah;
        }
        curr = curr->next;
    }
    return total;
}

// Function hitungNilaiPenjualan (F11): nilai penjualan = jumlah x harga satuan
float hitungNilaiPenjualan(float jumlah, float harga_satuan) {
    return jumlah * harga_satuan;
}

// Function hitungTotalBiayaDistribusi: menjumlahkan biaya_distribusi milik satu tanaman
double hitungTotalBiayaDistribusi(int id_tanaman) {
    double total = 0.0;
    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        if (curr->data.id_tanaman == id_tanaman) {
            total += curr->data.biaya_distribusi;
        }
        curr = curr->next;
    }
    return total;
}

// Function hitungJumlahTerdistribusi: jumlah yang sudah dikirim untuk satu transaksi penjualan
float hitungJumlahTerdistribusi(int id_transaksi) {
    float total = 0.0f;
    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        if (curr->data.id_transaksi == id_transaksi) {
            total += curr->data.jumlah;
        }
        curr = curr->next;
    }
    return total;
}

// =========================================================================
// 5. PEMBATALAN (MENGEMBALIKAN STOK) - dipanggil oleh Undo
// =========================================================================

// Function batalkanPenjualanById: stok dikembalikan, distribusi terkait transaksi ikut dihapus
int batalkanPenjualanById(int id_transaksi) {
    NodePenjualan *nodeTransaksiCari = cariTransaksiById(id_transaksi);
    if (nodeTransaksiCari == NULL) {
        return 0;
    }

    NodeTanaman *nodeTanamanCari = cariTanamanById(nodeTransaksiCari->data.id_tanaman);
    if (nodeTanamanCari != NULL) {
        float stokLama = nodeTanamanCari->data.stok;
        nodeTanamanCari->data.stok += nodeTransaksiCari->data.jumlah;
        catatPerubahanStok(nodeTanamanCari->data.id, nodeTanamanCari->data.nama, "Undo Penjualan", stokLama, nodeTanamanCari->data.stok);
    }

    // Hapus distribusi yang terkait transaksi ini (stok tidak berubah karena sudah dikurangi saat penjualan)
    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        NodeDistribusi *nodeBerikutnya = curr->next;
        if (curr->data.id_transaksi == id_transaksi) {
            hapusDistribusiById(curr->data.id_distribusi);
        }
        curr = nodeBerikutnya;
    }

    hapusTransaksiById(id_transaksi);
    return 1;
}

// Function batalkanDistribusiById: stok dikembalikan HANYA untuk pengiriman langsung (id_transaksi == 0)
int batalkanDistribusiById(int id_distribusi) {
    NodeDistribusi *nodeDistribusiCari = cariDistribusiById(id_distribusi);
    if (nodeDistribusiCari == NULL) {
        return 0;
    }

    if (nodeDistribusiCari->data.id_transaksi == 0) {
        NodeTanaman *nodeTanamanCari = cariTanamanById(nodeDistribusiCari->data.id_tanaman);
        if (nodeTanamanCari != NULL) {
            float stokLama = nodeTanamanCari->data.stok;
            nodeTanamanCari->data.stok += nodeDistribusiCari->data.jumlah;
            catatPerubahanStok(nodeTanamanCari->data.id, nodeTanamanCari->data.nama, "Undo Distribusi", stokLama, nodeTanamanCari->data.stok);
        }
    }

    hapusDistribusiById(id_distribusi);
    return 1;
}

/* MENU 5 (Biaya Produksi): Awal */
/* FITUR 1: Awal, Tambah biaya produksi (jenis biaya menentukan anggota union yang aktif) */
void tambahBiayaProduksi() {
    printf("\n======= Tambah Biaya Produksi =======\n");
    NodeTanaman *nodeTanamanBiaya = pilihTanamanDariInput();
    if (nodeTanamanBiaya == NULL) {
        return;
    }

    BiayaProduksi dataBiayaBaru;
    memset(&dataBiayaBaru, 0, sizeof(dataBiayaBaru));

    int pilihanJenis;
    printf("Jenis biaya: 1. Bibit | 2. Pupuk | 3. Tenaga Kerja | 4. Lainnya\n");
    if (inputAngkaBulat("Pilih jenis biaya (1 - 4)           : ", &pilihanJenis) != 1 || pilihanJenis < 1 || pilihanJenis > 4) {
        printf("\nJenis biaya tidak valid.\n");
        return;
    }
    dataBiayaBaru.jenis = (JenisBiaya)(pilihanJenis - 1);

    // Isi HANYA anggota union yang sesuai dengan tag 'jenis'
    switch (dataBiayaBaru.jenis) {
        case BIAYA_BIBIT:
        case BIAYA_PUPUK:
            if (inputAngkaDesimal("Masukkan jumlah barang (angka)    : ", &dataBiayaBaru.nilai.jumlah_barang) != 1 || dataBiayaBaru.nilai.jumlah_barang <= 0) {
                printf("\nJumlah barang harus berupa angka lebih besar dari nol.\n");
                return;
            }
            if (inputAngkaDesimal("Masukkan total biaya (Rp)         : ", &dataBiayaBaru.nominal_rupiah) != 1 || dataBiayaBaru.nominal_rupiah <= 0) {
                printf("\nTotal biaya harus berupa angka lebih besar dari nol.\n");
                return;
            }
            break;
        case BIAYA_TENAGA_KERJA:
            if (inputAngkaBulat("Masukkan jumlah hari kerja        : ", &dataBiayaBaru.nilai.jumlah_hari_kerja) != 1 || dataBiayaBaru.nilai.jumlah_hari_kerja <= 0) {
                printf("\nJumlah hari kerja harus berupa bilangan bulat lebih besar dari nol.\n");
                return;
            }
            if (inputAngkaDesimal("Masukkan total upah (Rp)          : ", &dataBiayaBaru.nominal_rupiah) != 1 || dataBiayaBaru.nominal_rupiah <= 0) {
                printf("\nTotal upah harus berupa angka lebih besar dari nol.\n");
                return;
            }
            break;
        case BIAYA_LAINNYA:
            if (inputAngkaDesimal("Masukkan biaya (Rp)               : ", &dataBiayaBaru.nilai.biaya_rupiah) != 1 || dataBiayaBaru.nilai.biaya_rupiah <= 0) {
                printf("\nBiaya harus berupa angka lebih besar dari nol.\n");
                return;
            }
            dataBiayaBaru.nominal_rupiah = dataBiayaBaru.nilai.biaya_rupiah;
            break;
    }

    inputTeks("Masukkan keterangan (opsional)    : ", dataBiayaBaru.keterangan, sizeof(dataBiayaBaru.keterangan));
    if (dataBiayaBaru.keterangan[0] == '\0') {
        strcpy(dataBiayaBaru.keterangan, "-");
    }

    dataBiayaBaru.id_biaya = id_biaya_terakhir;
    dataBiayaBaru.id_tanaman = nodeTanamanBiaya->data.id;
    masukkanBiayaKeList(dataBiayaBaru);

    printf("\nBiaya %s sebesar %s berhasil dicatat untuk %s!\n",
           NAMA_JENIS_BIAYA[dataBiayaBaru.jenis], teksRupiah(dataBiayaBaru.nominal_rupiah), nodeTanamanBiaya->data.nama);
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tampilkan rincian biaya produksi (ID tanaman 0 = semua tanaman) */
void tampilkanRincianBiaya() {
    int id_tanaman;
    printf("\n======= Rincian Biaya Produksi =======\n");
    if (inputAngkaBulat("Masukkan ID tanaman (0 = semua)     : ", &id_tanaman) != 1) {
        printf("\nInput ID tanaman tidak valid.\n");
        return;
    }

    int adaData = 0;
    double totalSemuaBiaya = 0.0;
    printf("\n========================================= Rincian Biaya Produksi =========================================\n");
    printf("%-8s | %-10s | %-14s | %-16s | %-16s | %-20s\n",
           "ID Biaya", "ID Tanaman", "Jenis", "Kuantitas", "Nominal", "Keterangan");
    printf("----------------------------------------------------------------------------------------------------------\n");

    NodeBiaya *curr = headBiaya;
    while (curr != NULL) {
        if (id_tanaman == 0 || curr->data.id_tanaman == id_tanaman) {
            char kuantitas[40];
            switch (curr->data.jenis) {    // baca anggota union sesuai tag
                case BIAYA_BIBIT:
                case BIAYA_PUPUK:
                    snprintf(kuantitas, sizeof(kuantitas), "%.2f unit", curr->data.nilai.jumlah_barang);
                    break;
                case BIAYA_TENAGA_KERJA:
                    snprintf(kuantitas, sizeof(kuantitas), "%d hari kerja", curr->data.nilai.jumlah_hari_kerja);
                    break;
                default:
                    snprintf(kuantitas, sizeof(kuantitas), "nominal langsung");
                    break;
            }
            printf("%-8d | %-10d | %-14s | %-16s | %-16s | %-20s\n",
                   curr->data.id_biaya, curr->data.id_tanaman, NAMA_JENIS_BIAYA[curr->data.jenis],
                   kuantitas, teksRupiah(curr->data.nominal_rupiah), curr->data.keterangan);
            totalSemuaBiaya += curr->data.nominal_rupiah;
            adaData = 1;
        }
        curr = curr->next;
    }

    if (!adaData) {
        printf("Belum ada data biaya produksi yang sesuai.\n");
    } else {
        printf("----------------------------------------------------------------------------------------------------------\n");
        printf("Total biaya produksi: %s\n", teksRupiah(totalSemuaBiaya));
    }
    printf("==========================================================================================================\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Hitung total biaya produksi satu tanaman (rincian per jenis memakai array) */
void tampilkanTotalBiaya() {
    printf("\n======= Total Biaya Produksi =======\n");
    NodeTanaman *nodeTanamanBiaya = pilihTanamanDariInput();
    if (nodeTanamanBiaya == NULL) {
        return;
    }

    double perJenis[JUMLAH_JENIS_BIAYA_TRX] = {0.0, 0.0, 0.0, 0.0};
    NodeBiaya *curr = headBiaya;
    while (curr != NULL) {
        if (curr->data.id_tanaman == nodeTanamanBiaya->data.id) {
            perJenis[curr->data.jenis] += curr->data.nominal_rupiah;
        }
        curr = curr->next;
    }

    printf("\nTotal biaya produksi %s:\n", nodeTanamanBiaya->data.nama);
    for (int j = 0; j < JUMLAH_JENIS_BIAYA_TRX; j++) {
        printf("  %-14s : %s\n", NAMA_JENIS_BIAYA[j], teksRupiah(perJenis[j]));
    }
    printf("  %-14s : %s\n", "TOTAL", teksRupiah(hitungTotalBiayaProduksi(nodeTanamanBiaya->data.id)));
    return;
}
/* FITUR 3: Akhir */


/* Tampilan MENU 5 */
void menu5BiayaProduksi() {
    int opsi;
    do {
        printf("\n========== Biaya Produksi ==========\n");
        printf("Ketik angka 0 - 3 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Input biaya produksi\n");
        printf("2. Tampilkan rincian biaya\n");
        printf("3. Hitung total biaya produksi\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tambahBiayaProduksi();
                break;
            case 2:
                tampilkanRincianBiaya();
                break;
            case 3:
                tampilkanTotalBiaya();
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
/* MENU 5: Akhir */


/* MENU 6 (Harga Jual): Awal */
/* FITUR 1: Awal, Tampilkan daftar harga jual */
void tampilkanDaftarHarga() {
    int adaData = 0;
    printf("\n============================ Daftar Harga Jual ============================\n");
    printf("%-6s | %-20s | %-8s | %-16s\n", "ID", "Nama Tanaman", "Satuan", "Harga Jual");
    printf("---------------------------------------------------------------------------\n");

    for (int i = 0; i < TABLE_SIZE_TANAMAN; i++) {
        NodeTanaman *curr = hashTableTanaman[i];
        while (curr != NULL) {
            printf("%-6d | %-20s | %-8s | %-16s\n",
                   curr->data.id, curr->data.nama, curr->data.satuan, teksRupiah(curr->data.harga_jual));
            adaData = 1;
            curr = curr->next;
        }
    }

    if (!adaData) {
        printf("Belum ada data tanaman yang tersimpan.\n");
    }
    printf("===========================================================================\n");
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tambah/perbarui harga jual per satuan untuk satu tanaman */
void aturHargaJual() {
    printf("\n======= Atur Harga Jual =======\n");
    NodeTanaman *nodeTanamanHarga = pilihTanamanDariInput();
    if (nodeTanamanHarga == NULL) {
        return;
    }

    printf("Harga jual %s saat ini: %s per %s\n",
           nodeTanamanHarga->data.nama, teksRupiah(nodeTanamanHarga->data.harga_jual), nodeTanamanHarga->data.satuan);

    float hargaJualBaru;
    if (inputAngkaDesimal("Masukkan harga jual baru (Rp)     : ", &hargaJualBaru) != 1 || hargaJualBaru <= 0) {
        printf("\nHarga jual harus berupa angka lebih besar dari nol.\n");
        return;
    }

    float hargaJualLama = nodeTanamanHarga->data.harga_jual;
    nodeTanamanHarga->data.harga_jual = hargaJualBaru;
    // TODO: Tambahkan function untuk push ke riwayat (AKSI_UBAH_HARGA, simpan hargaJualLama) setelah storage_undo dikerjakan
    (void)hargaJualLama;

    printf("\nHarga jual %s berhasil diperbarui menjadi %s per %s!\n",
           nodeTanamanHarga->data.nama, teksRupiah(hargaJualBaru), nodeTanamanHarga->data.satuan);
    return;
}
/* FITUR 2: Akhir */


/* Tampilan MENU 6 */
void menu6HargaJual() {
    int opsi;
    do {
        printf("\n========== Harga Jual ==========\n");
        printf("Ketik angka 0 - 2 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Tampilkan harga jual\n");
        printf("2. Tambah/perbarui harga jual\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                tampilkanDaftarHarga();
                break;
            case 2:
                aturHargaJual();
                break;
            case 0:
                printf("\nKembali ke menu utama...\n");
                break;
            default:
                printf("\nPilihan tidak valid! Silakan masukkan angka 0 - 2.\n");
                break;
        }
    } while (opsi != 0);
    return;
}
/* MENU 6: Akhir */


/* MENU 7 (Penjualan): Awal */
/* FITUR 1: Awal, Catat transaksi penjualan (validasi stok, hitung nilai, kurangi stok satu kali) */
void catatPenjualan() {
    printf("\n======= Catat Penjualan =======\n");
    NodeTanaman *nodeTanamanJual = pilihTanamanDariInput();
    if (nodeTanamanJual == NULL) {
        return;
    }
    if (nodeTanamanJual->data.harga_jual <= 0) {
        printf("\nHarga jual belum diatur. Atur dahulu di Menu 6.\n");
        return;
    }
    if (nodeTanamanJual->data.stok <= 0) {
        printf("\nStok %s kosong. Transaksi tidak dapat dilakukan.\n", nodeTanamanJual->data.nama);
        return;
    }

    printf("Komoditas: %s | Stok: %.2f %s | Harga: %s per %s\n",
           nodeTanamanJual->data.nama, nodeTanamanJual->data.stok, nodeTanamanJual->data.satuan,
           teksRupiah(nodeTanamanJual->data.harga_jual), nodeTanamanJual->data.satuan);

    TransaksiPenjualan dataTransaksiBaru;
    memset(&dataTransaksiBaru, 0, sizeof(dataTransaksiBaru));

    if (!inputTeks("Masukkan nama pembeli              : ", dataTransaksiBaru.nama_pembeli, sizeof(dataTransaksiBaru.nama_pembeli))) {
        printf("\nNama pembeli tidak boleh kosong.\n");
        return;
    }
    if (!inputTanggal("Masukkan tanggal transaksi (DD-MM-YYYY): ", dataTransaksiBaru.tanggal)) {
        return;
    }
    if (inputAngkaDesimal("Masukkan jumlah terjual (angka)    : ", &dataTransaksiBaru.jumlah) != 1 || dataTransaksiBaru.jumlah <= 0) {
        printf("\nJumlah terjual harus berupa angka lebih besar dari nol.\n");
        return;
    }

    // F10: Tolak transaksi jika jumlah melebihi stok tersedia
    if (dataTransaksiBaru.jumlah > nodeTanamanJual->data.stok) {
        printf("\nStatus : TRANSAKSI DITOLAK (diminta %.2f, stok tersedia %.2f %s)\n",
               dataTransaksiBaru.jumlah, nodeTanamanJual->data.stok, nodeTanamanJual->data.satuan);
        return;
    }

    float biayaDistribusi;
    if (inputAngkaDesimal("Masukkan biaya distribusi (0 jika tidak ada): ", &biayaDistribusi) != 1 || biayaDistribusi < 0) {
        printf("\nBiaya distribusi harus berupa angka minimal nol.\n");
        return;
    }

    Distribusi dataDistribusiBaru;
    memset(&dataDistribusiBaru, 0, sizeof(dataDistribusiBaru));
    if (biayaDistribusi > 0) {
        if (!inputTeks("Masukkan tujuan pengiriman         : ", dataDistribusiBaru.tujuan, sizeof(dataDistribusiBaru.tujuan))) {
            printf("\nTujuan pengiriman tidak boleh kosong.\n");
            return;
        }
    }

    // Semua input sudah valid, baru data diubah (stok hanya dipotong satu kali di sini)
    dataTransaksiBaru.id_transaksi = id_transaksi_terakhir;
    dataTransaksiBaru.id_tanaman = nodeTanamanJual->data.id;
    dataTransaksiBaru.harga_satuan = nodeTanamanJual->data.harga_jual;
    dataTransaksiBaru.total_penjualan = hitungNilaiPenjualan(dataTransaksiBaru.jumlah, dataTransaksiBaru.harga_satuan);
    insertTransaksiNode(dataTransaksiBaru);

    float stokLama = nodeTanamanJual->data.stok;
    nodeTanamanJual->data.stok -= dataTransaksiBaru.jumlah;
    catatPerubahanStok(nodeTanamanJual->data.id, nodeTanamanJual->data.nama, "Penjualan", stokLama, nodeTanamanJual->data.stok);

    if (biayaDistribusi > 0) {
        dataDistribusiBaru.id_distribusi = id_distribusi_terakhir;
        dataDistribusiBaru.id_transaksi = dataTransaksiBaru.id_transaksi;
        dataDistribusiBaru.id_tanaman = nodeTanamanJual->data.id;
        strcpy(dataDistribusiBaru.penerima, dataTransaksiBaru.nama_pembeli);
        strcpy(dataDistribusiBaru.tanggal_kirim, dataTransaksiBaru.tanggal);
        dataDistribusiBaru.jumlah = dataTransaksiBaru.jumlah;
        dataDistribusiBaru.biaya_distribusi = biayaDistribusi;
        strcpy(dataDistribusiBaru.status, STATUS_DISTRIBUSI[0]);
        insertDistribusiNode(dataDistribusiBaru);
    }

    // TODO: Tambahkan function untuk push ke riwayat (AKSI_TAMBAH_PENJUALAN, simpan stokLama) setelah storage_undo dikerjakan

    printf("\nID Transaksi     : %d\n", dataTransaksiBaru.id_transaksi);
    printf("Pembeli          : %s\n", dataTransaksiBaru.nama_pembeli);
    printf("Jumlah terjual   : %.2f %s\n", dataTransaksiBaru.jumlah, nodeTanamanJual->data.satuan);
    printf("Harga per %-6s : %s\n", nodeTanamanJual->data.satuan, teksRupiah(dataTransaksiBaru.harga_satuan));
    printf("Biaya distribusi : %s\n", teksRupiah(biayaDistribusi));
    printf("Nilai penjualan  : %s\n", teksRupiah(dataTransaksiBaru.total_penjualan));
    printf("Stok sebelum     : %.2f %s\n", stokLama, nodeTanamanJual->data.satuan);
    printf("Stok sesudah     : %.2f %s\n", nodeTanamanJual->data.stok, nodeTanamanJual->data.satuan);
    printf("Status           : Transaksi berhasil\n");
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tampilkan daftar transaksi penjualan */
void tampilkanDaftarPenjualan() {
    int adaData = 0;
    double totalSemuaPenjualan = 0.0;
    printf("\n=============================== Daftar Transaksi Penjualan ===============================\n");
    printf("%-6s | %-10s | %-18s | %-12s | %-10s | %-16s\n",
           "ID Trx", "ID Tanaman", "Pembeli", "Tanggal", "Jumlah", "Total");
    printf("----------------------------------------------------------------------------------------\n");

    NodePenjualan *curr = headPenjualan;
    while (curr != NULL) {
        printf("%-6d | %-10d | %-18s | %-12s | %-10.2f | %-16s\n",
               curr->data.id_transaksi, curr->data.id_tanaman, curr->data.nama_pembeli,
               curr->data.tanggal, curr->data.jumlah, teksRupiah(curr->data.total_penjualan));
        totalSemuaPenjualan += curr->data.total_penjualan;
        adaData = 1;
        curr = curr->next;
    }

    if (!adaData) {
        printf("Belum ada transaksi penjualan yang tersimpan.\n");
    } else {
        printf("----------------------------------------------------------------------------------------\n");
        printf("Total nilai penjualan: %s\n", teksRupiah(totalSemuaPenjualan));
    }
    printf("========================================================================================\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Hitung nilai penjualan (simulasi) dan periksa kecukupan stok */
void hitungNilaiPenjualanMenu() {
    printf("\n======= Hitung Nilai Penjualan =======\n");
    NodeTanaman *nodeTanamanHitung = pilihTanamanDariInput();
    if (nodeTanamanHitung == NULL) {
        return;
    }

    float jumlah;
    if (inputAngkaDesimal("Masukkan jumlah (angka)           : ", &jumlah) != 1 || jumlah <= 0) {
        printf("\nJumlah harus berupa angka lebih besar dari nol.\n");
        return;
    }

    printf("\nNilai penjualan = %.2f x %s = %s\n", jumlah, teksRupiah(nodeTanamanHitung->data.harga_jual),
           teksRupiah(hitungNilaiPenjualan(jumlah, nodeTanamanHitung->data.harga_jual)));
    if (jumlah > nodeTanamanHitung->data.stok) {
        printf("Peringatan: jumlah melebihi stok tersedia (%.2f %s).\n", nodeTanamanHitung->data.stok, nodeTanamanHitung->data.satuan);
    } else {
        printf("Stok mencukupi.\n");
    }
    return;
}
/* FITUR 3: Akhir */


/* Tampilan MENU 7 */
void menu7Penjualan() {
    int opsi;
    do {
        printf("\n========== Penjualan ==========\n");
        printf("Ketik angka 0 - 3 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Catat transaksi penjualan\n");
        printf("2. Tampilkan transaksi penjualan\n");
        printf("3. Hitung nilai penjualan & cek stok\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                catatPenjualan();
                break;
            case 2:
                tampilkanDaftarPenjualan();
                break;
            case 3:
                hitungNilaiPenjualanMenu();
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
/* MENU 7: Akhir */


/* MENU 8 (Distribusi): Awal */
/* FITUR 1: Awal, Catat pengiriman.
 *   - id_transaksi > 0 : pengiriman atas transaksi penjualan (stok TIDAK dikurangi lagi, sudah dikurangi saat penjualan)
 *   - id_transaksi = 0 : pengiriman langsung (stok dikurangi di sini dan dicatat ke riwayat stok) */
void catatDistribusi() {
    printf("\n======= Catat Distribusi =======\n");
    int id_transaksi;
    if (inputAngkaBulat("Masukkan ID transaksi (0 = kirim langsung): ", &id_transaksi) != 1 || id_transaksi < 0) {
        printf("\nID transaksi tidak valid.\n");
        return;
    }

    NodePenjualan *nodeTransaksiCari = NULL;
    NodeTanaman *nodeTanamanKirim = NULL;
    float batasJumlahKirim;

    if (id_transaksi > 0) {
        nodeTransaksiCari = cariTransaksiById(id_transaksi);
        if (nodeTransaksiCari == NULL) {
            printf("\nID transaksi tidak ditemukan.\n");
            return;
        }
        nodeTanamanKirim = cariTanamanById(nodeTransaksiCari->data.id_tanaman);
        batasJumlahKirim = nodeTransaksiCari->data.jumlah - hitungJumlahTerdistribusi(id_transaksi);
        if (nodeTanamanKirim == NULL || batasJumlahKirim <= 0.0001f) {
            printf("\nSeluruh jumlah pada transaksi ini sudah dicatat pengirimannya.\n");
            return;
        }
        printf("Pembeli: %s | Jumlah transaksi: %.2f | Belum dikirim: %.2f\n",
               nodeTransaksiCari->data.nama_pembeli, nodeTransaksiCari->data.jumlah, batasJumlahKirim);
    } else {
        nodeTanamanKirim = pilihTanamanDariInput();
        if (nodeTanamanKirim == NULL) {
            return;
        }
        batasJumlahKirim = nodeTanamanKirim->data.stok;
        if (batasJumlahKirim <= 0) {
            printf("\nStok %s kosong. Pengiriman tidak dapat dicatat.\n", nodeTanamanKirim->data.nama);
            return;
        }
        printf("Kirim langsung dari stok: tersedia %.2f %s\n", batasJumlahKirim, nodeTanamanKirim->data.satuan);
    }

    Distribusi dataDistribusiBaru;
    memset(&dataDistribusiBaru, 0, sizeof(dataDistribusiBaru));

    if (!inputTeks("Masukkan tujuan pengiriman         : ", dataDistribusiBaru.tujuan, sizeof(dataDistribusiBaru.tujuan))) {
        printf("\nTujuan pengiriman tidak boleh kosong.\n");
        return;
    }
    if (!inputTeks("Masukkan nama penerima             : ", dataDistribusiBaru.penerima, sizeof(dataDistribusiBaru.penerima))) {
        if (nodeTransaksiCari != NULL) {
            strcpy(dataDistribusiBaru.penerima, nodeTransaksiCari->data.nama_pembeli);   // default: pembeli
        } else {
            printf("\nNama penerima tidak boleh kosong.\n");
            return;
        }
    }
    if (!inputTanggal("Masukkan tanggal kirim (DD-MM-YYYY): ", dataDistribusiBaru.tanggal_kirim)) {
        return;
    }
    if (inputAngkaDesimal("Masukkan jumlah dikirim (angka)   : ", &dataDistribusiBaru.jumlah) != 1 || dataDistribusiBaru.jumlah <= 0) {
        printf("\nJumlah dikirim harus berupa angka lebih besar dari nol.\n");
        return;
    }
    if (dataDistribusiBaru.jumlah > batasJumlahKirim) {
        printf("\nDitolak: jumlah dikirim (%.2f) melebihi batas yang tersedia (%.2f).\n", dataDistribusiBaru.jumlah, batasJumlahKirim);
        return;
    }
    if (inputAngkaDesimal("Masukkan biaya distribusi (Rp)    : ", &dataDistribusiBaru.biaya_distribusi) != 1 || dataDistribusiBaru.biaya_distribusi < 0) {
        printf("\nBiaya distribusi harus berupa angka minimal nol.\n");
        return;
    }

    dataDistribusiBaru.id_distribusi = id_distribusi_terakhir;
    dataDistribusiBaru.id_transaksi = id_transaksi;
    dataDistribusiBaru.id_tanaman = nodeTanamanKirim->data.id;
    strcpy(dataDistribusiBaru.status, STATUS_DISTRIBUSI[0]);
    insertDistribusiNode(dataDistribusiBaru);

    if (id_transaksi == 0) {      // kirim langsung: stok berkurang
        float stokLama = nodeTanamanKirim->data.stok;
        nodeTanamanKirim->data.stok -= dataDistribusiBaru.jumlah;
        catatPerubahanStok(nodeTanamanKirim->data.id, nodeTanamanKirim->data.nama, "Distribusi Langsung", stokLama, nodeTanamanKirim->data.stok);
        printf("Stok %s berkurang dari %.2f menjadi %.2f %s.\n",
               nodeTanamanKirim->data.nama, stokLama, nodeTanamanKirim->data.stok, nodeTanamanKirim->data.satuan);
    }

    // TODO: Tambahkan function untuk push ke riwayat (AKSI_TAMBAH_DISTRIBUSI) setelah storage_undo dikerjakan

    printf("\nPengiriman berhasil dicatat dengan status \"%s\"!\n", dataDistribusiBaru.status);
    return;
}
/* FITUR 1: Akhir */


/* FITUR 2: Awal, Tampilkan daftar distribusi */
void tampilkanDaftarDistribusi() {
    int adaData = 0;
    double totalSemuaBiayaDistribusi = 0.0;
    printf("\n====================================== Daftar Distribusi ======================================\n");
    printf("%-6s | %-6s | %-12s | %-18s | %-14s | %-8s | %-14s | %-16s\n",
           "ID", "ID Trx", "Tgl Kirim", "Tujuan", "Penerima", "Jumlah", "Biaya", "Status");
    printf("-----------------------------------------------------------------------------------------------\n");

    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        printf("%-6d | %-6d | %-12s | %-18.18s | %-14.14s | %-8.2f | %-14s | %-16s\n",
               curr->data.id_distribusi, curr->data.id_transaksi, curr->data.tanggal_kirim,
               curr->data.tujuan, curr->data.penerima, curr->data.jumlah,
               teksRupiah(curr->data.biaya_distribusi), curr->data.status);
        totalSemuaBiayaDistribusi += curr->data.biaya_distribusi;
        adaData = 1;
        curr = curr->next;
    }

    if (!adaData) {
        printf("Belum ada data distribusi yang tersimpan.\n");
    } else {
        printf("-----------------------------------------------------------------------------------------------\n");
        printf("Total biaya distribusi: %s\n", teksRupiah(totalSemuaBiayaDistribusi));
    }
    printf("===============================================================================================\n");
    return;
}
/* FITUR 2: Akhir */


/* FITUR 3: Awal, Ubah status pengiriman */
void ubahStatusDistribusi() {
    printf("\n======= Ubah Status Pengiriman =======\n");
    int id_distribusi;
    if (inputAngkaBulat("Masukkan ID distribusi             : ", &id_distribusi) != 1) {
        printf("\nInput ID distribusi tidak valid.\n");
        return;
    }
    NodeDistribusi *nodeDistribusiUbah = cariDistribusiById(id_distribusi);
    if (nodeDistribusiUbah == NULL) {
        printf("\nID distribusi tidak ditemukan.\n");
        return;
    }

    printf("Status saat ini: %s\n", nodeDistribusiUbah->data.status);
    printf("1. Diproses | 2. Dalam Perjalanan | 3. Terkirim\n");
    int pilihan;
    if (inputAngkaBulat("Pilih status baru (1 - 3)          : ", &pilihan) != 1 || pilihan < 1 || pilihan > 3) {
        printf("\nPilihan status tidak valid.\n");
        return;
    }
    strcpy(nodeDistribusiUbah->data.status, STATUS_DISTRIBUSI[pilihan - 1]);
    printf("\nStatus pengiriman berhasil diubah menjadi \"%s\"!\n", nodeDistribusiUbah->data.status);
    return;
}
/* FITUR 3: Akhir */


/* FITUR 4: Awal, Hitung biaya distribusi dan rekap status pengiriman */
void hitungBiayaDistribusi() {
    int jumlahPengiriman = 0, perStatus[3] = {0, 0, 0};
    double totalSemuaBiayaDistribusi = 0.0;

    NodeDistribusi *curr = headDistribusi;
    while (curr != NULL) {
        totalSemuaBiayaDistribusi += curr->data.biaya_distribusi;
        for (int s = 0; s < 3; s++) {
            if (strcmp(curr->data.status, STATUS_DISTRIBUSI[s]) == 0) {
                perStatus[s]++;
            }
        }
        jumlahPengiriman++;
        curr = curr->next;
    }

    printf("\n======= Rekap Biaya Distribusi =======\n");
    printf("Jumlah pengiriman : %d\n", jumlahPengiriman);
    for (int s = 0; s < 3; s++) {
        printf("  %-17s : %d\n", STATUS_DISTRIBUSI[s], perStatus[s]);
    }
    printf("Total biaya distribusi: %s\n", teksRupiah(totalSemuaBiayaDistribusi));
    return;
}
/* FITUR 4: Akhir */


/* Tampilan MENU 8 */
void menu8Distribusi() {
    int opsi;
    do {
        printf("\n========== Distribusi ==========\n");
        printf("Ketik angka 0 - 4 untuk memilih submenu:\n");
        printf("0. Kembali ke menu utama\n");
        printf("1. Catat pengiriman\n");
        printf("2. Tampilkan daftar distribusi\n");
        printf("3. Ubah status pengiriman\n");
        printf("4. Hitung biaya distribusi\n");

        int hasilInput = inputAngkaBulat("Pilihan Anda: ", &opsi);
        if (hasilInput == -1) {
            opsi = 0;
        } else if (hasilInput == 0) {
            opsi = -1;
        }

        switch (opsi) {
            case 1:
                catatDistribusi();
                break;
            case 2:
                tampilkanDaftarDistribusi();
                break;
            case 3:
                ubahStatusDistribusi();
                break;
            case 4:
                hitungBiayaDistribusi();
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