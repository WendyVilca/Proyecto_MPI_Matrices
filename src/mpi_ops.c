#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "matrix_ops.h"
#include "mpi_ops.h"

#ifdef __linux__
#include <mpi.h>
#else
// Stubs mínimos para que CLion en Windows no marque error
typedef int MPI_Datatype;
#define MPI_DOUBLE 0
#define MPI_INT 0
#define MPI_SUM 0
#define MPI_COMM_WORLD 0
#define MPI_SUCCESS 0
static inline void MPI_Abort(int c, int e) { exit(e); }
static inline double MPI_Wtime() { return 0; }
static inline int MPI_Barrier(int c) { return 0; }
static inline int MPI_Comm_rank(int c, int* r) { *r=0; return 0; }
static inline int MPI_Comm_size(int c, int* s) { *s=1; return 0; }
static inline int MPI_Scatterv(const void* s, const int* c, const int* d, MPI_Datatype st, void* r, int rc, MPI_Datatype rt, int root, int comm) { return 0; }
static inline int MPI_Gatherv(const void* s, int sc, MPI_Datatype st, void* r, const int* c, const int* d, MPI_Datatype rt, int root, int comm) { return 0; }
static inline int MPI_Bcast(void* b, int c, MPI_Datatype d, int r, int comm) { return 0; }
static inline int MPI_Reduce(const void* s, void* r, int c, MPI_Datatype d, int op, int root, int comm) { return 0; }
#endif

#define TOLERANCIA_VERIFICACION 1e-9

// ============================================================================
// 1. IMPLEMENTACIÓN SCATTER
// ============================================================================
void multiplicar_matrices_mpi_scatter(const double* A, const double* B, double* C, int n) {
    int rango, tamano;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &tamano);

    int filas_base = n / tamano;
    int filas_extra = n % tamano;
    int filas_local = filas_base + (rango < filas_extra ? 1 : 0);

    double *A_local = NULL, *B_local = NULL, *C_local = NULL;

    // Asignar memoria solo si hay trabajo
    if (filas_local > 0) {
        A_local = (double*)malloc(filas_local * n * sizeof(double));
        B_local = (double*)malloc(n * n * sizeof(double));
        C_local = (double*)calloc(filas_local * n, sizeof(double));

        if (!A_local || !B_local || !C_local) {
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return;
        }
    }

    // Preparar conteos para Scatterv
    int *sendcounts = NULL, *displs = NULL;
    if (rango == 0) {
        sendcounts = (int*)malloc(tamano * sizeof(int));
        displs = (int*)malloc(tamano * sizeof(int)); // <--- CORREGIDO AQUI
        int offset = 0;
        for (int i = 0; i < tamano; i++) {
            int f = filas_base + (i < filas_extra ? 1 : 0);
            sendcounts[i] = f * n;
            displs[i] = offset; // <--- CORREGIDO AQUI
            offset += sendcounts[i];
        }
    }

    // A. Scatter de A
    if (filas_local > 0) {
        MPI_Scatterv(A, sendcounts, displs, MPI_DOUBLE, A_local, filas_local * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    } else {
        double dummy;
        MPI_Scatterv(A, sendcounts, displs, MPI_DOUBLE, &dummy, 0, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }

    // B. Broadcast de B
    if (filas_local > 0) {
        if (rango == 0) memcpy(B_local, B, n * n * sizeof(double));
        MPI_Bcast(B_local, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    } else {
        double dummy;
        MPI_Bcast(&dummy, 0, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }

    // C. Calcular localmente
    if (filas_local > 0) {
        for (int i = 0; i < filas_local; i++) {
            for (int j = 0; j < n; j++) {
                double suma = 0.0;
                for (int k = 0; k < n; k++) suma += A_local[i * n + k] * B_local[k * n + j];
                C_local[i * n + j] = suma;
            }
        }
    }

    // D. Gather de C
    if (filas_local > 0) {
        MPI_Gatherv(C_local, filas_local * n, MPI_DOUBLE, C, sendcounts, displs, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    } else {
        double dummy;
        MPI_Gatherv(&dummy, 0, MPI_DOUBLE, C, sendcounts, displs, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }

    if (filas_local > 0) { free(A_local); free(B_local); free(C_local); }
    if (rango == 0) { free(sendcounts); free(displs); }
}

// ============================================================================
// 2. IMPLEMENTACIÓN BROADCAST
// ============================================================================
void multiplicar_matrices_mpi_broadcast(const double* A, const double* B, double* C, int n) {
    int rango, tamano;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &tamano);

    double *A_local = (double*)malloc(n * n * sizeof(double));
    double *B_local = (double*)malloc(n * n * sizeof(double));
    double *C_local = (double*)calloc(n * n, sizeof(double));

    if (!A_local || !B_local || !C_local) { MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE); return; }

    if (rango == 0) {
        memcpy(A_local, A, n * n * sizeof(double));
        memcpy(B_local, B, n * n * sizeof(double));
    }

    MPI_Bcast(A_local, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(B_local, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    int filas_base = n / tamano;
    int filas_extra = n % tamano;
    int inicio = 0;
    for (int i = 0; i < rango; i++) inicio += filas_base + (i < filas_extra ? 1 : 0);
    int mi_n = filas_base + (rango < filas_extra ? 1 : 0);

    for (int i = inicio; i < inicio + mi_n; i++) {
        for (int j = 0; j < n; j++) {
            double suma = 0.0;
            for (int k = 0; k < n; k++) suma += A_local[i * n + k] * B_local[k * n + j];
            C_local[i * n + j] = suma;
        }
    }

    MPI_Reduce(C_local, C, n * n, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    free(A_local); free(B_local); free(C_local);
}

// ============================================================================
// 3. COMPARACIÓN (CORREGIDA - SIN DEADLOCK)
// ============================================================================
double medir_tiempo_mpi_paralelo(const double* A, const double* B, double* C, int n,
                                void (*func)(const double*, const double*, double*, int)) {
    // Barrera de inicio: Todos esperan aquí
    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    // Ejecutar función
    func(A, B, C, n);

    // Barrera de fin: Todos esperan aquí
    MPI_Barrier(MPI_COMM_WORLD);
    return MPI_Wtime() - start;
}

bool comparar_rendimiento_mpi(int n) {
    int rango;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);

    double *A=NULL, *B=NULL, *Cs=NULL, *Csc=NULL, *Cbc=NULL;

    // Asignar memoria (REAL solo en Root, DUMMY en Workers)
    if (rango == 0) {
        printf("\n=== COMPARACIÓN DE RENDIMIENTO MPI - Matriz %dx%d ===\n", n, n);
        A = crear_matriz(n); B = crear_matriz(n);
        Cs = crear_matriz(n); Csc = crear_matriz(n); Cbc = crear_matriz(n);
        llenar_matriz(A, n); llenar_matriz(B, n);
    } else {
        // Mallocs pequeños para que los workers no den error de NULL
        A = (double*)malloc(8); B = (double*)malloc(8);
        Cs = (double*)malloc(8); Csc = (double*)malloc(8); Cbc = (double*)malloc(8);
    }

    // 1. Secuencial (Solo Root mide, sin usar la barrera global)
    double t_sec = 0.0;
    if (rango == 0) {
        double start = MPI_Wtime();
        multiplicar_matrices_secuencial(A, B, Cs, n);
        t_sec = MPI_Wtime() - start;
    }

    // 2. Scatter (AQUI ESTABA EL ERROR: AHORA TODOS LLAMAN A ESTA LINEA)
    double t_sca = medir_tiempo_mpi_paralelo(A, B, Csc, n, multiplicar_matrices_mpi_scatter);

    // 3. Broadcast (AQUI ESTABA EL ERROR: AHORA TODOS LLAMAN A ESTA LINEA)
    double t_bca = medir_tiempo_mpi_paralelo(A, B, Cbc, n, multiplicar_matrices_mpi_broadcast);

    bool ok = true;
    if (rango == 0) {
        bool ok_sca = verificar_correccion_matriz(Cs, Csc, n, TOLERANCIA_VERIFICACION);
        bool ok_bca = verificar_correccion_matriz(Cs, Cbc, n, TOLERANCIA_VERIFICACION);
        ok = ok_sca && ok_bca;

        printf("Secuencial:    %.6f s\n", t_sec);
        printf("MPI Scatter:   %.6f s [%s]\n", t_sca, ok_sca ? "OK" : "ERR");
        printf("MPI Broadcast: %.6f s [%s]\n", t_bca, ok_bca ? "OK" : "ERR");
        if (t_sca > 0) printf("Speedup Scatter: %.2fx\n", t_sec / t_sca);

        liberar_matriz(A); liberar_matriz(B); liberar_matriz(Cs);
        liberar_matriz(Csc); liberar_matriz(Cbc);
    } else {
        free(A); free(B); free(Cs); free(Csc); free(Cbc);
    }

    return ok;
}

void ejecutar_pruebas_rendimiento(void) {
    int tests[] = {64, 128, 256};
    // Quitamos 256 si la PC es lenta, pero para 4 procesos está bien
    for(int i=0; i<3; i++) comparar_rendimiento_mpi(tests[i]);
}

