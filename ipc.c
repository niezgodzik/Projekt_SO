// Semafory, pamiec dzielona i kolejki komunikatow

#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>

#include "ipc.h"
#include "bledy.h"

int semid;
int shmid;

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
