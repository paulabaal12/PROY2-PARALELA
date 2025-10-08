#ifndef MPI_HELPERS_H
#define MPI_HELPERS_H

#include <mpi.h>
#include "search.h"

MPI_Datatype crear_tipo_resultado();
void recolectar_resultados(int rank, int size, Resultado *mi_res, MPI_Datatype mpi_resultado_type);

#endif
