#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include "search.h"
#include "utils.h"

Resultado realizar_busqueda_ciclica(int rank, int size, const char *prefix) {
    Resultado res = {0, "", 0};
    long long total = 1LL;
    for (int i = 0; i < LONGITUD_SUFIJO; i++) total *= BASE;

    char mi_resultado[64] = "";
    int encontrado_global = 0;
    MPI_Request *requests = NULL;
    int num_requests = 0;

    long long iteraciones = 0;

    for (long long i = rank; i < total && !encontrado_global; i += size) {
        iteraciones++;

        if (iteraciones % INTERVALO_CHECK == 0) {
            MPI_Status status;
            int flag;
            MPI_Iprobe(MPI_ANY_SOURCE, TAG_ENCONTRADO, MPI_COMM_WORLD, &flag, &status);
            if (flag) {
                MPI_Recv(mi_resultado, 64, MPI_CHAR, status.MPI_SOURCE, TAG_ENCONTRADO,
                         MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                encontrado_global = 1;
                printf("[Proceso %d] Notificación recibida. Hostname: %s\n", rank, mi_resultado);
                break;
            }
        }

        char sufijo[LONGITUD_SUFIJO + 1];
        numero_a_sufijo(i, sufijo);

        char hostname[64];
        snprintf(hostname, sizeof(hostname), "%s%s", prefix, sufijo);

        if (is_alive_sim(hostname)) {
            strcpy(mi_resultado, hostname);
            res.encontrado = 1;
            encontrado_global = 1;
            printf("[Proceso %d] ¡ENCONTRADO! %s (índice %lld)\n", rank, hostname, i);

            requests = malloc((size - 1) * sizeof(MPI_Request));
            for (int j = 0; j < size; j++) {
                if (j != rank) {
                    MPI_Isend(mi_resultado, 64, MPI_CHAR, j, TAG_ENCONTRADO,
                              MPI_COMM_WORLD, &requests[num_requests++]);
                }
            }
            break;
        }
    }

    if (num_requests > 0) {
        MPI_Waitall(num_requests, requests, MPI_STATUSES_IGNORE);
        free(requests);
    }

    res.iteraciones = iteraciones;
    strcpy(res.hostname, mi_resultado);
    return res;
}
