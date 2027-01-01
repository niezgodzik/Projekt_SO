// Semafory, pamiec dzielona i kolejki komunikatow

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>

#include "ipc.h"
#include "bledy.h"

#define ROZMIAR_KOMUNIKATU (sizeof(struct komunikat) - sizeof(long))

int semid = -1;
int shmid = -1;
int msgid[ILE_KOLEJEK] = {-1, -1, -1, -1, -1, -1, -1};

void blad_tworzenia(char *opis)
{
    perror(opis);
    usun_ipc();
    exit(1);
}

void utworz_semafory(int N)
{
    key_t klucz;

    klucz = ftok(".", 'A');
    if (klucz == -1)
        blad_tworzenia("ftok");

    semid = semget(klucz, ILE_SEMAFOROW, IPC_CREAT | IPC_EXCL | 0600);
    if (semid == -1)
        blad_tworzenia("semget");

    if (semctl(semid, SEM_PAMIEC, SETVAL, 1) == -1)
        blad_tworzenia("semctl SEM_PAMIEC");
    if (semctl(semid, SEM_WEJSCIE, SETVAL, N) == -1)
        blad_tworzenia("semctl SEM_WEJSCIE");
}

void usun_semafory(void)
{
    if (semid != -1 && semctl(semid, 0, IPC_RMID) == -1)
        perror("semctl IPC_RMID");
}

void zmien_semafor(int nr, int zmiana)
{
    struct sembuf operacja;
    operacja.sem_num = nr;
    operacja.sem_op = zmiana;
    operacja.sem_flg = 0;

    // EINTR - czekanie przerwal sygnal, trzeba ponowic
    while (semop(semid, &operacja, 1) == -1) {
        if (errno != EINTR)
            blad_systemowy("semop");
    }
}

void opusc(int nr)
{
    zmien_semafor(nr, -1);
}

void podnies(int nr)
{
    zmien_semafor(nr, 1);
}

struct stan_banku *utworz_pamiec(void)
{
    key_t klucz;
    struct stan_banku *bank;

    klucz = ftok(".", 'A');
    if (klucz == -1)
        blad_tworzenia("ftok");

    shmid = shmget(klucz, sizeof(struct stan_banku), IPC_CREAT | IPC_EXCL | 0600);
    if (shmid == -1)
        blad_tworzenia("shmget");

    bank = (struct stan_banku *)shmat(shmid, NULL, 0);
    if (bank == (struct stan_banku *)-1)
        blad_tworzenia("shmat");

    return bank;
}

void odlacz_pamiec(struct stan_banku *bank)
{
    if (shmdt(bank) == -1)
        perror("shmdt");
}

void usun_pamiec(void)
{
    if (shmid != -1 && shmctl(shmid, IPC_RMID, NULL) == -1)
        perror("shmctl IPC_RMID");
}

void utworz_kolejki(void)
{
    key_t klucz;
    int i;

    for (i = 0; i < ILE_KOLEJEK; i++) {
        klucz = ftok(".", 'A' + i);
        if (klucz == -1)
            blad_tworzenia("ftok");

        msgid[i] = msgget(klucz, IPC_CREAT | IPC_EXCL | 0600);
        if (msgid[i] == -1)
            blad_tworzenia("msgget");
    }
}

void usun_kolejki(void)
{
    int i;

    for (i = 0; i < ILE_KOLEJEK; i++) {
        if (msgid[i] != -1 && msgctl(msgid[i], IPC_RMID, NULL) == -1)
            perror("msgctl IPC_RMID");
    }
}

void usun_ipc(void)
{
    usun_kolejki();
    usun_pamiec();
    usun_semafory();
}

struct stan_banku *dolacz_ipc(void)
{
    key_t klucz;
    struct stan_banku *bank;
    int i;

    klucz = ftok(".", 'A');
    if (klucz == -1)
        blad_systemowy("ftok");

    semid = semget(klucz, ILE_SEMAFOROW, 0600);
    if (semid == -1)
        blad_systemowy("semget");

    shmid = shmget(klucz, sizeof(struct stan_banku), 0600);
    if (shmid == -1)
        blad_systemowy("shmget");

    bank = (struct stan_banku *)shmat(shmid, NULL, 0);
    if (bank == (struct stan_banku *)-1)
        blad_systemowy("shmat");

    for (i = 0; i < ILE_KOLEJEK; i++) {
        klucz = ftok(".", 'A' + i);
        if (klucz == -1)
            blad_systemowy("ftok");
        msgid[i] = msgget(klucz, 0600);
        if (msgid[i] == -1)
            blad_systemowy("msgget");
    }

    return bank;
}

void wyslij(int nr, struct komunikat *kom)
{
    while (msgsnd(msgid[nr], kom, ROZMIAR_KOMUNIKATU, 0) == -1) {
        if (errno != EINTR)
            blad_systemowy("msgsnd");
    }
}

// zwraca 0 gdy odebrano, -1 gdy czekanie przerwal sygnal albo (IPC_NOWAIT) kolejka jest pusta
int sprobuj_odebrac(int nr, long typ, struct komunikat *kom, int flagi)
{
    if (msgrcv(msgid[nr], kom, ROZMIAR_KOMUNIKATU, typ, flagi) == -1) {
        if (errno != EINTR && errno != ENOMSG)
            blad_systemowy("msgrcv");
        return -1;
    }
    return 0;
}

void odbierz(int nr, long typ, struct komunikat *kom)
{
    while (sprobuj_odebrac(nr, typ, kom, 0) == -1)
        ;
}
