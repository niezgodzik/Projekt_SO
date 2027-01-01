#ifndef IPC_H
#define IPC_H

#include "bank.h"

#define SEM_PAMIEC 0     // dostep do pamieci dzielonej
#define SEM_WEJSCIE 1    // wolne miejsca w budynku
#define ILE_SEMAFOROW 2

#define KOL_PROSBY 0       // od klientow do biletomatow
#define KOL_ODPOWIEDZI 1   // do klientow, mtype = PID klienta
#define KOL_STANOWISKA 2   // kolejki do stanowisk: 2 + numer stanowiska
#define ILE_KOLEJEK (KOL_STANOWISKA + ILE_STANOWISK)

#define TYP_AUTOMATU 1     // mtype prosby o bilet: 1 - pierwszy automat, 2 - drugi
#define TYP_BEZ_KOLEJKI 1  // w kolejce do stanowiska nizszy typ jest odbierany pierwszy
#define TYP_ZWYKLY 2

void utworz_semafory(int N);
void usun_semafory(void);
void opusc(int nr);
void podnies(int nr);
void zmien_semafor(int nr, int zmiana);

struct stan_banku *utworz_pamiec(void);
void odlacz_pamiec(struct stan_banku *bank);
void usun_pamiec(void);

void utworz_kolejki(void);
void usun_kolejki(void);
void wyslij(int nr, struct komunikat *kom);
int sprobuj_odebrac(int nr, long typ, struct komunikat *kom, int flagi);
void odbierz(int nr, long typ, struct komunikat *kom);

struct stan_banku *dolacz_ipc(void);
void usun_ipc(void);

#endif
