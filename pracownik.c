// Pracownik - obsluguje klientow na jednym stanowisku

#include <stdio.h>
#include <stdlib.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

char *nazwy[ILE_STANOWISK] = {"DKI", "DKB", "EKH", "DKZ", "KASA"};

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
    sprintf(tekst, "Pracownik %s: start", nazwy[stanowisko]);
    zapisz_log(tekst);

    odlacz_pamiec(bank);
    return 0;
}
