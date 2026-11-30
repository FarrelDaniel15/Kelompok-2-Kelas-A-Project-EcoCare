#ifdef storage_undo_h
#define storage_undo_h


void muatData(void);

void muatTanaman(void)
void muatPanen(void);
void muatTransaksi(void);
void muatBiaya(void);
void muatRiwayat(void);
void muatDistribusi(void);

void simpanTanaman(void);
void simpanPanen(void);
void simpanTransaksi(void);
void simpanBiaya(void);
void simpanRiwayat(void);
void simpanDistribusi(void);



int simpanData(void);
void bebaskanSemua(void);
#endif
