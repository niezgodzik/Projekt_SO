// Biletomat - wydaje klientom bilety do stanowisk

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

#define CZAS_BILETU 500000    // w mikrosekundach

// zamyka sie, gdy czeka mniej niz N/2 osob; kto juz stoi w jego kolejce, dostanie bilet
void sprawdz_zamkniecie(struct stan_banku *bank, int nr)
{
    int czeka = bank->kolejka_automatu[0] + bank->kolejka_automatu[1];
    char tekst[100];

    if (bank->automat_czynny[0] && bank->automat_czynny[1] && 2 * czeka < bank->par.N) {
        bank->automat_czynny[nr] = 0;
        sprintf(tekst, "Biletomat %d: zamyka sie, w jego kolejce zostalo %d osob",
                nr + 1, bank->kolejka_automatu[nr]);
        zapisz_log(tekst);
    }
}

void wydaj_bilet(struct stan_banku *bank, int nr)
{
    struct komunikat kom;
    char tekst[100];

    odbierz(KOL_PROSBY, TYP_AUTOMATU + nr, &kom);
    usleep(CZAS_BILETU);

    opusc(SEM_PAMIEC);
    if (bank->zostalo[kom.stanowisko] == 0) {
        kom.nr_biletu = 0;
        sprintf(tekst, "Biletomat %d: limit %s wyczerpany, brak biletu dla klienta %d",
                nr + 1, nazwy[kom.stanowisko], kom.pid_klienta);
    } else {
        if (bank->zostalo[kom.stanowisko] > 0)
            bank->zostalo[kom.stanowisko]--;
        bank->ostatni_bilet[kom.stanowisko]++;
        kom.nr_biletu = bank->ostatni_bilet[kom.stanowisko];
        sprintf(tekst, "Biletomat %d: bilet %s nr %d dla klienta %d",
                nr + 1, nazwy[kom.stanowisko], kom.nr_biletu, kom.pid_klienta);
    }
    zapisz_log(tekst);

    kom.mtype = kom.pid_klienta;
    wyslij(KOL_ODPOWIEDZI, &kom);

    // przed podnies, zeby kolejka do stanowiska szla wedlug numerow biletow
    if (kom.nr_biletu != 0) {
        kom.mtype = TYP_STANOWISKA + kom.stanowisko;
        wyslij(KOL_PROSBY, &kom);
    }

    bank->kolejka_automatu[nr]--;
    sprawdz_zamkniecie(bank, nr);
    podnies(SEM_PAMIEC);
}

int main(int argc, char *argv[])
{
    struct stan_banku *bank;
    int nr;
    char tekst[100];

    if (argc != 2 || (nr = atoi(argv[1])) < 0 || nr > 1) {
        fprintf(stderr, "Uzycie: ./biletomat nr_automatu (0-1)\n");
        exit(1);
    }

    bank = dolacz_ipc();
    sprintf(tekst, "Biletomat %d: start", nr + 1);
    zapisz_log(tekst);

    while (1)
        wydaj_bilet(bank, nr);
}
