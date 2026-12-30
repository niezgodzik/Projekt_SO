#ifndef BILETY_H
#define BILETY_H

#include "bank.h"

int nowy_bilet(struct stan_banku *bank, int stanowisko);
void wrecz_bilet(struct komunikat *kom);

#endif
