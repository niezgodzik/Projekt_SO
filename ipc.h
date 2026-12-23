#ifndef IPC_H
#define IPC_H

#define SEM_PAMIEC 0     // dostep do pamieci dzielonej
#define SEM_WEJSCIE 1    // wolne miejsca w budynku
#define ILE_SEMAFOROW 2

void utworz_semafory(int N);
void usun_semafory(void);
void opusc(int nr);
void podnies(int nr);

#endif
