// Dyrektor - program glowny, uruchamia i konczy symulacje

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#include "bank.h"
#include "ipc.h"
#include "logi.h"

#define MAX_N 1000        // gorna granica dla N
#define MAX_LIMIT 1000    // gorna granica dla limitow L1, L2, L3

void uzycie_i_koniec(void)
{
    fprintf(stderr, "Uzycie: ./dyrektor N K L1 L2 L3 Tp Tk\n");
    fprintf(stderr, "Przyklad: ./dyrektor 20 10 5 5 5 8 16\n");
    exit(1);
}

// zamienia napis na liczbe calkowita
// zwraca 0 gdy sie udalo, -1 gdy napis nie jest liczba
int zamien_na_liczbe(char *napis, int *wynik)
{
    char *koniec;
    long liczba;

    errno = 0;
    liczba = strtol(napis, &koniec, 10);

    if (errno != 0 || koniec == napis || *koniec != '\0')
        return -1;
    if (liczba < INT_MIN || liczba > INT_MAX)
        return -1;

    *wynik = (int)liczba;
    return 0;
}

void wczytaj_parametry(int argc, char *argv[], struct parametry *p)
{
    int wartosci[7];
    int i;

    if (argc != 8) {
        fprintf(stderr, "Blad: podano %d parametrow, a potrzeba 7\n", argc - 1);
        uzycie_i_koniec();
    }

    for (i = 0; i < 7; i++) {
        if (zamien_na_liczbe(argv[i + 1], &wartosci[i]) == -1) {
            fprintf(stderr, "Blad: parametr nr %d (\"%s\") nie jest liczba calkowita\n",
                    i + 1, argv[i + 1]);
            uzycie_i_koniec();
        }
    }

    p->N = wartosci[0];
    p->K = wartosci[1];
    p->L1 = wartosci[2];
    p->L2 = wartosci[3];
    p->L3 = wartosci[4];
    p->Tp = wartosci[5];
    p->Tk = wartosci[6];

    if (p->N < 2 || p->N > MAX_N) {
        fprintf(stderr, "Blad: N musi byc z zakresu 2-%d\n", MAX_N);
        uzycie_i_koniec();
    }

    if (2 * p->K < p->N || p->K >= p->N) {
        fprintf(stderr, "Blad: K musi byc z zakresu %d-%d (N/2 <= K < N)\n", (p->N + 1) / 2, p->N - 1);
        uzycie_i_koniec();
    }
    if (p->L1 < 0 || p->L1 > MAX_LIMIT || p->L2 < 0 || p->L2 > MAX_LIMIT ||
        p->L3 < 0 || p->L3 > MAX_LIMIT) {
        fprintf(stderr, "Blad: limity L1, L2, L3 musza byc z zakresu 0-%d\n", MAX_LIMIT);
        uzycie_i_koniec();
    }
    if (p->Tp < 0 || p->Tp > 23) {
        fprintf(stderr, "Blad: Tp musi byc godzina z zakresu 0-23\n");
        uzycie_i_koniec();
    }
    if (p->Tk <= p->Tp || p->Tk > 24) {
        fprintf(stderr, "Blad: Tk musi byc pozniej niz Tp i nie pozniej niz 24\n");
        uzycie_i_koniec();
    }
}

void ustaw_stan_poczatkowy(struct stan_banku *bank, struct parametry par)
{
    bank->par = par;
    bank->zostalo_DKB = par.L1;
    bank->zostalo_DKZ = par.L2;
    bank->zostalo_EKH = par.L3;
    bank->w_budynku = 0;
    bank->kolejka_automatu[0] = 0;
    bank->kolejka_automatu[1] = 0;
    bank->automat_czynny[0] = 1;
    bank->automat_czynny[1] = 0;
}

int main(int argc, char *argv[])
{
    struct parametry par;
    struct stan_banku *bank;

    wczytaj_parametry(argc, argv, &par);

    printf("Dyrektor: N=%d K=%d L1=%d L2=%d L3=%d, bank czynny %d-%d\n",
           par.N, par.K, par.L1, par.L2, par.L3, par.Tp, par.Tk);

    utworz_semafory(par.N);
    bank = utworz_pamiec();
    ustaw_stan_poczatkowy(bank, par);
    utworz_kolejki();
    printf("Dyrektor: struktury IPC utworzone\n");

    usun_kolejki();
    usun_pamiec(bank);
    usun_semafory();
    printf("Dyrektor: struktury IPC usuniete\n");

    return 0;
}
