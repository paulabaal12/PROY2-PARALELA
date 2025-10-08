#ifndef SEARCH_H
#define SEARCH_H

#include <mpi.h>

#define TAG_ENCONTRADO 100
#define INTERVALO_CHECK 1000

typedef struct {
    int encontrado;
    char hostname[64];
    long long iteraciones;
} Resultado;

Resultado realizar_busqueda_ciclica(int rank, int size, const char *prefix);
#endif
