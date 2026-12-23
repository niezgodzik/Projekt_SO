// Semafory, pamiec dzielona i kolejki komunikatow

#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>

#include "ipc.h"
#include "bledy.h"

#define ROZMIAR_KOMUNIKATU (sizeof(struct komunikat) - sizeof(long))

int semid;
int shmid;
int msgid[ILE_KOLEJEK];

void utworz_semafory(int N)
{
    key_t klucz;

    klucz = ftok(".", 'A');
    if (klucz == -1)
        blad_systemowy("ftok");

    semid = semget(klucz, ILE_SEMAFOROW, IPC_CREAT | IPC_EXCL | 0600);
    if (semid == -1)
        blad_systemowy("semget");

    if (semctl(semid, SEM_PAMIEC, SETVAL, 1) == -1)
        blad_systemowy("semctl SEM_PAMIEC");
    if (semctl(semid, SEM_WEJSCIE, SETVAL, N) == -1)
        blad_systemowy("semctl SEM_WEJSCIE");
}

void usun_semafory(void)
{
    if (semctl(semid, 0, IPC_RMID) == -1)
        blad_systemowy("semctl IPC_RMID");
}

void opusc(int nr)
{
    struct sembuf operacja;
    operacja.sem_num = nr;
    operacja.sem_op = -1;
    operacja.sem_flg = 0;

    // EINTR - czekanie przerwal sygnal, trzeba ponowic
    while (semop(semid, &operacja, 1) == -1) {
        if (errno != EINTR)
            blad_systemowy("semop opusc");
    }
}

void podnies(int nr)
{
    struct sembuf operacja;
    operacja.sem_num = nr;
    operacja.sem_op = 1;
    operacja.sem_flg = 0;

    while (semop(semid, &operacja, 1) == -1) {
        if (errno != EINTR)
            blad_systemowy("semop podnies");
    }
}

struct stan_banku *utworz_pamiec(void)
{
    key_t klucz;
    struct stan_banku *bank;

    klucz = ftok(".", 'A');
    if (klucz == -1)
        blad_systemowy("ftok");

    shmid = shmget(klucz, sizeof(struct stan_banku), IPC_CREAT | IPC_EXCL | 0600);
    if (shmid == -1)
        blad_systemowy("shmget");

    bank = (struct stan_banku *)shmat(shmid, NULL, 0);
    if (bank == (struct stan_banku *)-1)
        blad_systemowy("shmat");

    return bank;
}

void usun_pamiec(struct stan_banku *bank)
{
    if (shmdt(bank) == -1)
        blad_systemowy("shmdt");
    if (shmctl(shmid, IPC_RMID, NULL) == -1)
        blad_systemowy("shmctl IPC_RMID");
}

void utworz_kolejki(void)
{
    key_t klucz;
    int i;

    for (i = 0; i < ILE_KOLEJEK; i++) {
        klucz = ftok(".", 'A' + i);
        if (klucz == -1)
            blad_systemowy("ftok");

        msgid[i] = msgget(klucz, IPC_CREAT | IPC_EXCL | 0600);
        if (msgid[i] == -1)
            blad_systemowy("msgget");
    }
}

void usun_kolejki(void)
{
    int i;

    for (i = 0; i < ILE_KOLEJEK; i++) {
        if (msgctl(msgid[i], IPC_RMID, NULL) == -1)
            blad_systemowy("msgctl IPC_RMID");
    }
}

void wyslij(int nr, struct komunikat *kom)
{
    while (msgsnd(msgid[nr], kom, ROZMIAR_KOMUNIKATU, 0) == -1) {
        if (errno != EINTR)
            blad_systemowy("msgsnd");
    }
}

void odbierz(int nr, long typ, struct komunikat *kom)
{
    while (msgrcv(msgid[nr], kom, ROZMIAR_KOMUNIKATU, typ, 0) == -1) {
        if (errno != EINTR)
            blad_systemowy("msgrcv");
    }
}
