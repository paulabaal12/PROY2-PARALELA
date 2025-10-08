#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "mpi_helpers.h"

MPI_Datatype crear_tipo_resultado() {
    MPI_Datatype mpi_resultado_type;
    int blocklengths[3] = {1, 64, 1};
    MPI_Aint displacements[3];
    MPI_Datatype types[3] = {MPI_INT, MPI_CHAR, MPI_LONG_LONG};

    displacements[0] = offsetof(Resultado, encontrado);
    displacements[1] = offsetof(Resultado, hostname);
    displacements[2] = offsetof(Resultado, iteraciones);

    MPI_Type_create_struct(3, blocklengths, displacements, types, &mpi_resultado_type);
    MPI_Type_commit(&mpi_resultado_type);
    return mpi_resultado_type;
}

void recolectar_resultados(int rank, int size, Resultado *mi_res, MPI_Datatype mpi_resultado_type) {
    Resultado *todos_resultados = NULL;

    if (rank == 0)
        todos_resultados = malloc(size * sizeof(Resultado));

    MPI_Gather(mi_res, 1, mpi_resultado_type,
               todos_resultados, 1, mpi_resultado_type,
               0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("\n═══════════════════════════════════════════════════\n");
        printf("RESULTADOS FINALES\n");
        printf("═══════════════════════════════════════════════════\n");
        printf("%-10s %-15s %-30s %-15s\n", "Proceso", "Encontrado", "Hostname", "Iteraciones");
        printf("──────────────────────────────────────────────────────\n");

        int total_encontrados = 0;
        for (int i = 0; i < size; i++) {
            printf("%-10d %-15s %-30s %-15lld\n",
                   i,
                   todos_resultados[i].encontrado ? "SÍ" : "NO",
                   todos_resultados[i].encontrado ? todos_resultados[i].hostname : "-",
                   todos_resultados[i].iteraciones);

            if (todos_resultados[i].encontrado) total_encontrados++;
        }

        if (total_encontrados > 0)
            printf("\n→ Se encontró el hostname activo.\n");
        else
            printf("\nNo se encontró el hostname objetivo.\n");

        free(todos_resultados);
    }
}
