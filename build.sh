#!/bin/bash

set -e 

echo "[BUILD] Removendo executável antigo"
rm -f ./nox

echo "[BUILD] Compilando Nox"
# -pthread: required because the codebase uses pthread_mutex (e.g. memory logger / runtime synchronization).
# Logging is chosen at runtime by main (-debug=...), so no -D flag is needed.
gcc -Wall -Wextra -Werror -Wpedantic -std=c11 -fsanitize=address,undefined -pthread -lm -g main_files/main.c -o nox

echo "[BUILD] Configurando permissões"
chmod +x ./nox

echo "[BUILD] Done"