// Bilety do stanowisk - obie funkcje wywolywac miedzy opusc a podnies SEM_PAMIEC,
// zeby kolejka do stanowiska szla wedlug numerow biletow

#include "ipc.h"
#include "bilety.h"

// zwraca numer biletu albo 0, gdy limit stanowiska jest wyczerpany
int nowy_bilet(struct stan_banku *bank, int stanowisko)
{
    if (bank->zostalo[stanowisko] == 0)
        return 0;
    if (bank->zostalo[stanowisko] > 0)
        bank->zostalo[stanowisko]--;
    bank->ostatni_bilet[stanowisko]++;
    return bank->ostatni_bilet[stanowisko];
}

void wrecz_bilet(struct komunikat *kom)
{
    kom->mtype = kom->pid_klienta;
    wyslij(KOL_ODPOWIEDZI, kom);

    if (kom->nr_biletu != 0) {
        kom->mtype = kom->vip ? TYP_BEZ_KOLEJKI : TYP_ZWYKLY;
        wyslij(KOL_STANOWISKA + kom->stanowisko, kom);
    }
}
