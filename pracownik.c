// Pracownik - obsluguje klientow na jednym stanowisku

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

void obsluz_klienta(int stanowisko)
{
    struct komunikat kom;
    char tekst[100];

    odbierz(KOL_PROSBY, TYP_STANOWISKA + stanowisko, &kom);
    sprintf(tekst, "Pracownik %s %d: obsluguje klienta %d, bilet nr %d",
            nazwy[stanowisko], getpid(), kom.pid_klienta, kom.nr_biletu);
    zapisz_log(tekst);

    sleep(1);

    sprintf(tekst, "Pracownik %s %d: obsluzyl klienta %d",
            nazwy[stanowisko], getpid(), kom.pid_klienta);
    zapisz_log(tekst);
    kom.mtype = kom.pid_klienta;
    wyslij(KOL_ODPOWIEDZI, &kom);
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

    bank = dolacz_ipc();
    sprintf(tekst, "Pracownik %s %d: start", nazwy[stanowisko], getpid());
    zapisz_log(tekst);

    while (stanowisko == KASA)
        obsluz_klienta(stanowisko);

    odlacz_pamiec(bank);
    return 0;
}
