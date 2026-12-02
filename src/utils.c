#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../include/utils.h"

// Function teksRupiah untuk mengubah angka menjadi teks "Rp 1.200.000" (8 buffer bergilir)
const char *teksRupiah(double nilai) {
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
int bacaBarisInput(const char *prompt, char *buf, size_t ukuran) {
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
int inputAngkaBulat(const char *prompt, int *hasil) {
    char buf[64], *akhir;
    if (!bacaBarisInput(prompt, buf, sizeof(buf))) {
        return -1;
    }
    long v = strtol(buf, &akhir, 10);
    if (akhir == buf || *akhir != '\0' || v > 2147483647L || v < -2147483647L) {
        return 0;
    }
    *hasil = (int)v;
    return 1;
}

// Function inputAngkaDesimal. Return: 1 valid, 0 tidak valid, -1 input berakhir (EOF)
int inputAngkaDesimal(const char *prompt, float *hasil) {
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
int inputTeks(const char *prompt, char *buf, size_t ukuran) {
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
int tanggalValid(const char *t) {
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
int inputTanggal(const char *prompt, char *out) {
    char buf[32];
    if (!bacaBarisInput(prompt, buf, sizeof(buf)) || !tanggalValid(buf)) {
        printf("\nFormat tanggal harus DD-MM-YYYY dan tanggal harus valid.\n");
        return 0;
    }
    strcpy(out, buf);
    return 1;
}

// Function inputKonfirmasi untuk pertanyaan y/n. Return: 1 jika y/Y
int inputKonfirmasi(const char *prompt) {
    char buf[16];
    if (!bacaBarisInput(prompt, buf, sizeof(buf))) {
        return 0;
    }
    return buf[0] == 'y' || buf[0] == 'Y';
}
