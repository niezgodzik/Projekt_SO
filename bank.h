// Wspolne definicje dla wszystkich programow

#ifndef BANK_H
#define BANK_H

struct parametry {
    int N;      // maksymalna liczba klientow w budynku
    int K;      // od ilu osob w kolejce po bilet wlacza sie drugi automat
    int L1;     // dzienny limit przyjec DKB
    int L2;     // dzienny limit przyjec DKZ
    int L3;     // dzienny limit przyjec EKH
    int Tp;     // godzina otwarcia banku
    int Tk;     // godzina zamkniecia banku
};

#endif
