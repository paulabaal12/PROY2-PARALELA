#include <stdio.h>
#include <mpi.h>
#include "search.h"
#include "mpi_helpers.h"

int main(int argc, char **argv) {
    int rank, size;
    const char PREFIX[] = "host-A-";

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (rank == 0) {
        printf("═══════════════════════════════════════════════════\n");
        printf(" BÚSQUEDA PARALELA DE HOSTNAMES - DIVISIÓN CÍCLICA\n");
        printf("═══════════════════════════════════════════════════\n");
        printf("Número de procesos: %d\n", size);
        printf("Prefijo: %s\n", PREFIX);
        printf("Iniciando búsqueda...\n\n");
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double inicio = MPI_Wtime();

    Resultado mi_res = realizar_busqueda_ciclica(rank, size, PREFIX);

    MPI_Datatype mpi_resultado_type = crear_tipo_resultado();
    recolectar_resultados(rank, size, &mi_res, mpi_resultado_type);

    double fin = MPI_Wtime();
    if (rank == 0)
        printf("\nTiempo total de ejecución: %.6f segundos\n", fin - inicio);

    MPI_Type_free(&mpi_resultado_type);
    MPI_Finalize();
    return 0;
}
