#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAG_ENCONTRADO 100
#define INTERVALO_CHECK 1000
#define LONGITUD_SUFIJO 7

// Alfabeto: a-z y 0-9 (36 caracteres)
const char ALFABETO[] = "0123456789abcdefghijklmnopqrstuvwxyz";
const int BASE = 36;


// Hostname objetivo específico
const char HOSTNAME_OBJETIVO[] = "host-A-0abc123";

// Simulación de verificación de hostname
// Solo responde TRUE si es exactamente el hostname objetivo
int is_alive_sim(const char *hostname) {
    return strcmp(hostname, HOSTNAME_OBJETIVO) == 0;
}

// Convierte un número a sufijo en base 36
void numero_a_sufijo(long long num, char *sufijo) {
    for (int i = LONGITUD_SUFIJO - 1; i >= 0; i--) {
        sufijo[i] = ALFABETO[num % BASE];
        num /= BASE;
    }
    sufijo[LONGITUD_SUFIJO] = '\0';
}

int main(int argc, char** argv) {
    int rank, size;
    double tiempo_inicio, tiempo_fin;
    
    // Inicializar MPI
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    // Prefijo del hostname
    const char PREFIX[] = "host-A-";
    
    // Total de combinaciones: 36^7
    long long total = 1LL;
    for (int i = 0; i < LONGITUD_SUFIJO; i++) {
        total *= BASE;
    }
    
    if (rank == 0) {
        printf("═══════════════════════════════════════════════════\n");
        printf("  BÚSQUEDA PARALELA DE HOSTNAMES - DIVISIÓN CÍCLICA\n");
        printf("═══════════════════════════════════════════════════\n");
        printf("Total de combinaciones: %lld\n", total);
        printf("Número de procesos: %d\n", size);
        printf("Cada proceso explorará aproximadamente: %lld combinaciones\n", total/size);
        printf("Prefijo: %s\n", PREFIX);
        printf("Hostname objetivo: %s\n", HOSTNAME_OBJETIVO);
        printf("Iniciando búsqueda...\n\n");
    }
    
    // Variables para resultados
    char mi_resultado[64] = "";
    int encontrado_local = 0;
    int encontrado_global = 0;  // Para detener cuando alguien encuentre
    MPI_Request *requests = NULL;
    int num_requests = 0;
    
    // Sincronizar antes de empezar
    MPI_Barrier(MPI_COMM_WORLD);
    tiempo_inicio = MPI_Wtime();
    
    // ═══════════════════════════════════════════════════════════
    // BÚSQUEDA CON DIVISIÓN CÍCLICA
    // ═══════════════════════════════════════════════════════════
    
    long long iteraciones = 0;
    
    // DIVISIÓN CÍCLICA: proceso i toma índices i, i+size, i+2*size, ...
    for (long long i = rank; i < total && !encontrado_global; i += size) {
        iteraciones++;
        
        // Verificar periódicamente si alguien ya encontró
        if (iteraciones % INTERVALO_CHECK == 0) {
            MPI_Status status;
            int flag;
            MPI_Iprobe(MPI_ANY_SOURCE, TAG_ENCONTRADO, MPI_COMM_WORLD, &flag, &status);
            
            if (flag) {
                // Alguien encontró, recibir el mensaje
                MPI_Recv(mi_resultado, 64, MPI_CHAR, status.MPI_SOURCE,
                        TAG_ENCONTRADO, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                encontrado_global = 1;
                printf("[Proceso %d] Recibí notificación. Hostname: %s. Deteniendo búsqueda (iteración: %lld)...\n", 
                       rank, mi_resultado, iteraciones);
                break;
            }
        }
        
        // Generar sufijo desde el índice i
        char sufijo[LONGITUD_SUFIJO + 1];
        numero_a_sufijo(i, sufijo);
        
        // Formar hostname completo
        char hostname[64];
        snprintf(hostname, sizeof(hostname), "%s%s", PREFIX, sufijo);
        
        // Verificar si este hostname responde
        if (is_alive_sim(hostname)) {
            // ¡Encontrado!
            strcpy(mi_resultado, hostname);
            encontrado_local = 1;
            encontrado_global = 1;
            
            printf("[Proceso %d] ¡ENCONTRÉ! Hostname: %s (índice: %lld, iteración: %lld)\n", 
                   rank, hostname, i, iteraciones);
            
            // Notificar a todos los demás procesos usando MPI_Isend (no bloqueante)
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
    
    // Esperar a que se completen todos los envíos
    if (num_requests > 0) {
        MPI_Waitall(num_requests, requests, MPI_STATUSES_IGNORE);
        free(requests);
    }
    
    // Sincronizar todos los procesos
    MPI_Barrier(MPI_COMM_WORLD);
    tiempo_fin = MPI_Wtime();
    
    // ═══════════════════════════════════════════════════════════
    // RECOLECCIÓN Y REPORTE DE RESULTADOS
    // ═══════════════════════════════════════════════════════════
    
    // Estructura para recolectar resultados
    typedef struct {
        int encontrado;
        char hostname[64];
        long long iteraciones;
    } Resultado;
    
    Resultado mi_res = {encontrado_local, "", iteraciones};
    strcpy(mi_res.hostname, mi_resultado);
    
    // Crear tipo MPI para la estructura
    MPI_Datatype mpi_resultado_type;
    int blocklengths[3] = {1, 64, 1};
    MPI_Aint displacements[3];
    MPI_Datatype types[3] = {MPI_INT, MPI_CHAR, MPI_LONG_LONG};
    
    displacements[0] = offsetof(Resultado, encontrado);
    displacements[1] = offsetof(Resultado, hostname);
    displacements[2] = offsetof(Resultado, iteraciones);
    
    MPI_Type_create_struct(3, blocklengths, displacements, types, &mpi_resultado_type);
    MPI_Type_commit(&mpi_resultado_type);
    
    // Recolectar todos los resultados en proceso 0
    Resultado *todos_resultados = NULL;
    if (rank == 0) {
        todos_resultados = malloc(size * sizeof(Resultado));
    }
    
    MPI_Gather(&mi_res, 1, mpi_resultado_type,
               todos_resultados, 1, mpi_resultado_type,
               0, MPI_COMM_WORLD);
    
    // Proceso 0 muestra los resultados
    if (rank == 0) {
        printf("\n═══════════════════════════════════════════════════\n");
        printf("                RESULTADOS FINALES\n");
        printf("═══════════════════════════════════════════════════\n");
        printf("Tiempo total de ejecución: %.6f segundos\n\n", tiempo_fin - tiempo_inicio);
        
        int total_encontrados = 0;
        printf("Resumen por proceso:\n");
        printf("%-10s %-15s %-30s %-15s\n", "Proceso", "Encontrado", "Hostname", "Iteraciones");
        printf("─────────────────────────────────────────────────────────────────────\n");
        
        for (int i = 0; i < size; i++) {
            printf("%-10d %-15s %-30s %-15lld\n",
                   i,
                   todos_resultados[i].encontrado ? "SÍ" : "NO",
                   todos_resultados[i].encontrado ? todos_resultados[i].hostname : "-",
                   todos_resultados[i].iteraciones);
            
            if (todos_resultados[i].encontrado) {
                total_encontrados++;
            }
        }
        
        printf("\n");
        if (total_encontrados > 0) {
            printf("Se encontró el hostname activo!\n");
            for (int i = 0; i < size; i++) {
                if (todos_resultados[i].encontrado) {
                    printf("  → %s (encontrado por proceso %d)\n", 
                        todos_resultados[i].hostname, i);
                }
            }
        } else {
            printf("No se encontró el hostname objetivo.\n");
        }
        
        printf("═══════════════════════════════════════════════════\n");
        
        free(todos_resultados);
    }
    
    MPI_Type_free(&mpi_resultado_type);
    MPI_Finalize();
    
    return 0;
}