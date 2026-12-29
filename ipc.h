#ifndef IPC_H
#define IPC_H

#include "bank.h"

#define SEM_PAMIEC 0     // dostep do pamieci dzielonej
#define SEM_WEJSCIE 1    // wolne miejsca w budynku
#define ILE_SEMAFOROW 2

#define KOL_PROSBY 0       // od klientow do biletomatow i pracownikow
#define KOL_ODPOWIEDZI 1   // do klientow, mtype = PID klienta
#define ILE_KOLEJEK 2

#define TYP_AUTOMATU 1     // mtype prosby o bilet: 1 - pierwszy automat, 2 - drugi
#define TYP_STANOWISKA 10  // mtype kolejki do stanowiska: 10 + numer stanowiska

void utworz_semafory(int N);
void usun_semafory(void);
void opusc(int nr);
void podnies(int nr);

struct stan_banku *utworz_pamiec(void);
void odlacz_pamiec(struct stan_banku *bank);
void usun_pamiec(void);

void utworz_kolejki(void);
void usun_kolejki(void);
void wyslij(int nr, struct komunikat *kom);
void odbierz(int nr, long typ, struct komunikat *kom);

struct stan_banku *dolacz_ipc(void);
void usun_ipc(void);

#endif
