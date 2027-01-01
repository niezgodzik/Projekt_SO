#ifndef LOGI_H
#define LOGI_H

#include "bank.h"

extern char *nazwy[ILE_STANOWISK];

int utworz_logi(void);
void zapisz_log(char *tekst);
void zapisz_raport(struct komunikat *kom);

#endif
