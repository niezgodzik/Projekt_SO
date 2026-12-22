// Obsluga bledow funkcji systemowych

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "bledy.h"

void blad_systemowy(char *opis)
{
    int numer = errno;

    perror(opis);
    fprintf(stderr, "errno = %d\n", numer);
    exit(1);
}
