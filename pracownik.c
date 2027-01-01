// Pracownik - obsluguje klientow na jednym stanowisku

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ipc.h>

#include "bank.h"
#include "ipc.h"
#include "bilety.h"
#include "logi.h"
#include "bledy.h"

#define PROCENT_SKIEROWAN 10

volatile sig_atomic_t koniec = 0;

// alarm ponawia przerwanie, gdyby sygnal przyszedl tuz przed rozpoczeciem czekania w msgrcv
void obsluga_sygnalu(int sig)
{
    (void)sig;
    koniec = 1;
    alarm(1);
}

void ustaw_sygnaly(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = obsluga_sygnalu;
    if (sigaction(SIGUSR1, &sa, NULL) == -1 || sigaction(SIGALRM, &sa, NULL) == -1)
        blad_systemowy("sigaction");
}

void skieruj_klienta(struct stan_banku *bank, struct komunikat *kom, int cel)
{
    char tekst[100];

    kom->wystawil = kom->stanowisko;
    kom->stanowisko = cel;

    opusc(SEM_PAMIEC);
    kom->nr_biletu = nowy_bilet(bank, cel);
    if (kom->nr_biletu == 0) {
        sprintf(tekst, "Pracownik %s %d: %s juz nie przyjmuje, klient %d wpisany do raportu",
                nazwy[kom->wystawil], getpid(), nazwy[cel], kom->pid_klienta);
        zapisz_raport(kom);
    } else {
        if (kom->wystawil != DKI)
            kom->urzednik = kom->wystawil;
        sprintf(tekst, "Pracownik %s %d: kieruje klienta %d do %s, bilet nr %d",
                nazwy[kom->wystawil], getpid(), kom->pid_klienta, nazwy[cel], kom->nr_biletu);
    }
    zapisz_log(tekst);
    wrecz_bilet(kom);
    podnies(SEM_PAMIEC);
}

void obsluz_klienta(struct stan_banku *bank, int stanowisko)
{
    int cele[4] = {DKB, EKH, DKZ, KASA};
    struct komunikat kom;
    int kieruje;
    char tekst[100];

    while (sprobuj_odebrac(KOL_STANOWISKA + stanowisko, -TYP_ZWYKLY, &kom, 0) == -1) {
        if (koniec)
            return;
    }
    if (kom.urzednik == stanowisko)
        sprintf(tekst, "Pracownik %s %d: przyjmuje bez kolejki klienta %d po oplacie",
                nazwy[stanowisko], getpid(), kom.pid_klienta);
    else
        sprintf(tekst, "Pracownik %s %d: obsluguje klienta %d, bilet nr %d%s",
                nazwy[stanowisko], getpid(), kom.pid_klienta, kom.nr_biletu,
                kom.vip ? ", VIP bez kolejki" : "");
    zapisz_log(tekst);

    sleep(1);

    sprintf(tekst, "Pracownik %s %d: obsluzyl klienta %d",
            nazwy[stanowisko], getpid(), kom.pid_klienta);
    zapisz_log(tekst);

    kieruje = rand() % 100 < PROCENT_SKIEROWAN && time(NULL) < bank->zamkniecie;
    if (kieruje && stanowisko == DKI) {
        skieruj_klienta(bank, &kom, cele[rand() % 4]);
    } else if (kieruje && stanowisko != KASA && kom.urzednik == -1) {
        skieruj_klienta(bank, &kom, KASA);
    } else {
        kom.mtype = kom.pid_klienta;
        kom.nr_biletu = 0;
        wyslij(KOL_ODPOWIEDZI, &kom);
    }
}

// ostatni pracownik zamyka stanowisko i odsyla klientow, ktorzy stoja w kolejce
void zakoncz_prace(struct stan_banku *bank, int stanowisko)
{
    struct komunikat kom;
    char tekst[100];

    opusc(SEM_PAMIEC);
    sprintf(tekst, "Pracownik %s %d: dostal sygnal 1, konczy prace", nazwy[stanowisko], getpid());
    zapisz_log(tekst);
    bank->pracuje[stanowisko]--;
    if (bank->pracuje[stanowisko] == 0) {
        bank->zostalo[stanowisko] = 0;
        while (sprobuj_odebrac(KOL_STANOWISKA + stanowisko, 0, &kom, IPC_NOWAIT) == 0) {
            sprintf(tekst, "Pracownik %s %d: nie przyjal klienta %d, wpis do raportu",
                    nazwy[stanowisko], getpid(), kom.pid_klienta);
            zapisz_log(tekst);
            zapisz_raport(&kom);
            kom.mtype = kom.pid_klienta;
            kom.nr_biletu = 0;
            kom.urzednik = -1;
            wyslij(KOL_ODPOWIEDZI, &kom);
        }
    }
    podnies(SEM_PAMIEC);
}

int main(int argc, char *argv[])
{
    struct stan_banku *bank;
    int stanowisko;
    char tekst[100];

    if (argc != 2 || (stanowisko = atoi(argv[1])) < 0 || stanowisko >= ILE_STANOWISK) {
        fprintf(stderr, "Uzycie: ./pracownik stanowisko (0-%d)\n", ILE_STANOWISK - 1);
        exit(1);
    }

    ustaw_sygnaly();
    srand(time(NULL) + getpid());
    bank = dolacz_ipc();
    sprintf(tekst, "Pracownik %s %d: start", nazwy[stanowisko], getpid());
    zapisz_log(tekst);

    while (!koniec)
        obsluz_klienta(bank, stanowisko);

    zakoncz_prace(bank, stanowisko);
    odlacz_pamiec(bank);
    return 0;
}
