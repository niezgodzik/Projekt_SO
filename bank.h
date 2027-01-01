// Wspolne definicje dla wszystkich programow

#ifndef BANK_H
#define BANK_H

#include <time.h>

#define DKI 0
#define DKB 1
#define EKH 2
#define DKZ 3
#define KASA 4
#define ILE_STANOWISK 5

#define SEKUND_NA_GODZINE 2    // tyle trwa w symulacji jedna godzina

struct parametry {
    int N;      // maksymalna liczba klientow w budynku
    int K;      // od ilu osob w kolejce po bilet wlacza sie drugi automat
    int L1;     // dzienny limit przyjec DKB
    int L2;     // dzienny limit przyjec DKZ
    int L3;     // dzienny limit przyjec EKH
    int Tp;     // godzina otwarcia banku
    int Tk;     // godzina zamkniecia banku
};

struct stan_banku {
    struct parametry par;
    time_t zamkniecie;          // chwila, w ktorej mija godzina Tk
    int zostalo[ILE_STANOWISK]; // ile osob moze jeszcze przyjac stanowisko, -1 - bez limitu
    int pracuje[ILE_STANOWISK]; // ilu pracownikow jest na stanowisku
    int w_budynku;
    int kolejka_automatu[2];    // liczba osob w kolejce do automatu
    int automat_czynny[2];
    int ostatni_bilet[ILE_STANOWISK];
};

struct komunikat {
    long mtype;
    int pid_klienta;
    int stanowisko;
    int nr_biletu;
    int urzednik;       // do kogo klient wroci po oplacie w kasie, -1 - do nikogo
    int wystawil;       // stanowisko, ktore dalo bilet, -1 - biletomat
    int vip;
};

#endif
