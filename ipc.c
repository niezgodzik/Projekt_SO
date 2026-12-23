// Semafory, pamiec dzielona i kolejki komunikatow

#include <errno.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#include "ipc.h"
#include "bledy.h"

int semid;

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
