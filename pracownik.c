// Pracownik - obsluguje klientow na jednym stanowisku

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "bilety.h"
#include "logi.h"

#define PROCENT_SKIEROWAN 10

void skieruj_klienta(struct stan_banku *bank, struct komunikat *kom)
{
    int cele[4] = {DKB, EKH, DKZ, KASA};
    char tekst[100];

    kom->stanowisko = cele[rand() % 4];

    opusc(SEM_PAMIEC);
    kom->nr_biletu = nowy_bilet(bank, kom->stanowisko);
    if (kom->nr_biletu == 0) {
        sprintf(tekst, "Pracownik DKI %d: brak terminow %s dla klienta %d, wpis do raportu",
                getpid(), nazwy[kom->stanowisko], kom->pid_klienta);
        zapisz_log(tekst);
        sprintf(tekst, "%d - skierowanie do %s - wystawil DKI",
                kom->pid_klienta, nazwy[kom->stanowisko]);
        zapisz_raport(tekst);
    } else {
        sprintf(tekst, "Pracownik DKI %d: kieruje klienta %d do %s, bilet nr %d",
                getpid(), kom->pid_klienta, nazwy[kom->stanowisko], kom->nr_biletu);
        zapisz_log(tekst);
    }
    wrecz_bilet(kom);
    podnies(SEM_PAMIEC);
}

void skieruj_do_kasy(struct stan_banku *bank, struct komunikat *kom)
{
    char tekst[100];

    kom->urzednik = kom->stanowisko;
    kom->stanowisko = KASA;

    opusc(SEM_PAMIEC);
    kom->nr_biletu = nowy_bilet(bank, KASA);
    sprintf(tekst, "Pracownik %s %d: wysyla klienta %d do KASA po oplate, bilet nr %d",
            nazwy[kom->urzednik], getpid(), kom->pid_klienta, kom->nr_biletu);
    zapisz_log(tekst);
    wrecz_bilet(kom);
    podnies(SEM_PAMIEC);
}

void obsluz_klienta(struct stan_banku *bank, int stanowisko)
{
    struct komunikat kom;
    int kieruje;
    char tekst[100];

    odbierz(KOL_STANOWISKA + stanowisko, -TYP_ZWYKLY, &kom);
    if (kom.urzednik == stanowisko)
        sprintf(tekst, "Pracownik %s %d: przyjmuje bez kolejki klienta %d po oplacie",
                nazwy[stanowisko], getpid(), kom.pid_klienta);
    else
        sprintf(tekst, "Pracownik %s %d: obsluguje klienta %d, bilet nr %d",
                nazwy[stanowisko], getpid(), kom.pid_klienta, kom.nr_biletu);
    zapisz_log(tekst);

    sleep(1);

    sprintf(tekst, "Pracownik %s %d: obsluzyl klienta %d",
            nazwy[stanowisko], getpid(), kom.pid_klienta);
    zapisz_log(tekst);

    kieruje = rand() % 100 < PROCENT_SKIEROWAN && time(NULL) < bank->zamkniecie;
    if (kieruje && stanowisko == DKI) {
        skieruj_klienta(bank, &kom);
    } else if (kieruje && stanowisko != KASA && kom.urzednik == -1) {
        skieruj_do_kasy(bank, &kom);
    } else {
        kom.mtype = kom.pid_klienta;
        kom.nr_biletu = 0;
        wyslij(KOL_ODPOWIEDZI, &kom);
    }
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

    srand(time(NULL) + getpid());
    bank = dolacz_ipc();
    sprintf(tekst, "Pracownik %s %d: start", nazwy[stanowisko], getpid());
    zapisz_log(tekst);

    while (1)
        obsluz_klienta(bank, stanowisko);
}
