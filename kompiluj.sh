#!/bin/bash
# Kompilacja wszystkich programow projektu

for program in dyrektor biletomat pracownik klient
do
    gcc -Wall -Wextra -pthread -o $program $program.c ipc.c bilety.c logi.c bledy.c || exit 1
done
echo "Kompilacja OK"
