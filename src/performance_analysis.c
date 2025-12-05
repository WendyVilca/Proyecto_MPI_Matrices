#include "performance_analysis.h"
#include "matrix_ops.h"
#include "mpi_ops.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifdef __linux__
#include <mpi.h>
#include <unistd.h>
#else
// Modo secuencial (Windows o sin MPI)
#include <windows.h>

typedef int MPI_Datatype;
#define MPI_DOUBLE 0
#define MPI_INT 0
#define MPI_SUM 0
#define MPI_COMM_WORLD 0

__attribute__((unused)) static int MPI_Comm_rank(int comm, int* rank) {
    (void)comm;
    *rank = 0;
    return 0;
}

__attribute__((unused)) static int MPI_Barrier(int comm) {
    (void)comm;
    return 0;
}

static double MPI_Wtime(void) {
    return (double)clock() / CLOCKS_PER_SEC;
}
#endif

// ============================================================================
// INICIALIZACIÓN Y CONFIGURACIÓN
// ============================================================================

void inicializar_dataset_rendimiento(DatasetRendimiento* dataset) {
    if (dataset == NULL) return;

    dataset->num_resultados = 0;
    dataset->num_tamanios = 0;
    dataset->num_procesos = 0;

    for (int i = 0; i < MAX_TAMANIOS * MAX_PROCESOS; i++) {
        dataset->resultados[i].tamanio_matriz = 0;
        dataset->resultados[i].num_procesos = 0;
        dataset->resultados[i].tiempo_secuencial = 0.0;
        dataset->resultados[i].tiempo_scatter = 0.0;
        dataset->resultados[i].tiempo_broadcast = 0.0;
        dataset->resultados[i].speedup_scatter = 0.0;
        dataset->resultados[i].speedup_broadcast = 0.0;
        dataset->resultados[i].eficiencia_scatter = 0.0;
        dataset->resultados[i].eficiencia_broadcast = 0.0;
        dataset->resultados[i].correcto_scatter = false;
        dataset->resultados[i].correcto_broadcast = false;
    }

    for (int i = 0; i < MAX_TAMANIOS; i++) {
        dataset->tamanios_matrices[i] = 0;
    }

    for (int i = 0; i < MAX_PROCESOS; i++) {
        dataset->procesos_probados[i] = 0;
    }
}

void agregar_tamanio_matriz(DatasetRendimiento* dataset, int tamanio) {
    if (dataset == NULL || dataset->num_tamanios >= MAX_TAMANIOS) return;

    for (int i = 0; i < dataset->num_tamanios; i++) {
        if (dataset->tamanios_matrices[i] == tamanio) return;
    }

    dataset->tamanios_matrices[dataset->num_tamanios++] = tamanio;
}

void agregar_numero_procesos(DatasetRendimiento* dataset, int procesos) {
    if (dataset == NULL || dataset->num_procesos >= MAX_PROCESOS) return;

    for (int i = 0; i < dataset->num_procesos; i++) {
        if (dataset->procesos_probados[i] == procesos) return;
    }

    dataset->procesos_probados[dataset->num_procesos++] = procesos;
}

// ============================================================================
// ANÁLISIS ESTADÍSTICO
// ============================================================================

double calcular_media(const double* datos, int n) {
    if (datos == NULL || n <= 0) return 0.0;

    double suma = 0.0;
    for (int i = 0; i < n; i++) {
        suma += datos[i];
    }
    return suma / n;
}

double calcular_speedup(double tiempo_secuencial, double tiempo_paralelo) {
    if (tiempo_paralelo <= 0.0) return 0.0;
    return tiempo_secuencial / tiempo_paralelo;
}

double calcular_eficiencia(double speedup, int num_procesos) {
    if (num_procesos <= 0) return 0.0;
    return (speedup / num_procesos) * 100.0;
}

double calcular_desviacion_estandar(const double* datos, int n) {
    if (datos == NULL || n <= 1) return 0.0;

    double media = calcular_media(datos, n);
    double suma_cuadrados = 0.0;

    for (int i = 0; i < n; i++) {
        double diff = datos[i] - media;
        suma_cuadrados += diff * diff;
    }

    return sqrt(suma_cuadrados / (n - 1));
}

// ============================================================================
// MEDICIÓN DE RENDIMIENTO
// ============================================================================

ResultadoRendimiento medir_rendimiento_single(int tamanio_matriz, int num_procesos) {
    ResultadoRendimiento resultado = {0};

    int rango;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);

    if (rango == 0) {
        printf("Midiendo rendimiento: Matriz %dx%d con %d procesos...\n",
               tamanio_matriz, tamanio_matriz, num_procesos);

        double* A = crear_matriz(tamanio_matriz);
        double* B = crear_matriz(tamanio_matriz);
        double* C_secuencial = crear_matriz(tamanio_matriz);
        double* C_scatter = crear_matriz(tamanio_matriz);
        double* C_broadcast = crear_matriz(tamanio_matriz);

        if (!A || !B || !C_secuencial || !C_scatter || !C_broadcast) {
            fprintf(stderr, "Error: No se pudieron crear matrices para prueba\n");
            return resultado;
        }

        llenar_matriz(A, tamanio_matriz);
        llenar_matriz(B, tamanio_matriz);

        double tiempos_secuencial[REPETICIONES_POR_PRUEBA];
        for (int i = 0; i < REPETICIONES_POR_PRUEBA; i++) {
            double inicio = MPI_Wtime();
            multiplicar_matrices_secuencial(A, B, C_secuencial, tamanio_matriz);
            tiempos_secuencial[i] = MPI_Wtime() - inicio;
        }
        resultado.tiempo_secuencial = calcular_media(tiempos_secuencial, REPETICIONES_POR_PRUEBA);

        double tiempos_scatter[REPETICIONES_POR_PRUEBA];
        for (int i = 0; i < REPETICIONES_POR_PRUEBA; i++) {
            MPI_Barrier(MPI_COMM_WORLD);
            double inicio = MPI_Wtime();
            multiplicar_matrices_mpi_scatter(A, B, C_scatter, tamanio_matriz);
            MPI_Barrier(MPI_COMM_WORLD);
            tiempos_scatter[i] = MPI_Wtime() - inicio;
        }
        resultado.tiempo_scatter = calcular_media(tiempos_scatter, REPETICIONES_POR_PRUEBA);

        double tiempos_broadcast[REPETICIONES_POR_PRUEBA];
        for (int i = 0; i < REPETICIONES_POR_PRUEBA; i++) {
            MPI_Barrier(MPI_COMM_WORLD);
            double inicio = MPI_Wtime();
            multiplicar_matrices_mpi_broadcast(A, B, C_broadcast, tamanio_matriz);
            MPI_Barrier(MPI_COMM_WORLD);
            tiempos_broadcast[i] = MPI_Wtime() - inicio;
        }
        resultado.tiempo_broadcast = calcular_media(tiempos_broadcast, REPETICIONES_POR_PRUEBA);

        resultado.correcto_scatter = verificar_correccion_matriz(
            C_secuencial, C_scatter, tamanio_matriz, TOLERANCIA_VERIFICACION);
        resultado.correcto_broadcast = verificar_correccion_matriz(
            C_secuencial, C_broadcast, tamanio_matriz, TOLERANCIA_VERIFICACION);

        resultado.speedup_scatter = calcular_speedup(resultado.tiempo_secuencial, resultado.tiempo_scatter);
        resultado.speedup_broadcast = calcular_speedup(resultado.tiempo_secuencial, resultado.tiempo_broadcast);
        resultado.eficiencia_scatter = calcular_eficiencia(resultado.speedup_scatter, num_procesos);
        resultado.eficiencia_broadcast = calcular_eficiencia(resultado.speedup_broadcast, num_procesos);

        liberar_matriz(A);
        liberar_matriz(B);
        liberar_matriz(C_secuencial);
        liberar_matriz(C_scatter);
        liberar_matriz(C_broadcast);

        printf("   Medición completada: Secuencial=%.6fs, Scatter=%.6fs, Broadcast=%.6fs\n",
               resultado.tiempo_secuencial, resultado.tiempo_scatter, resultado.tiempo_broadcast);
    } else {
        double* A_dummy = crear_matriz(1);
        double* B_dummy = crear_matriz(1);
        double* C_dummy = crear_matriz(1);

        if (A_dummy && B_dummy && C_dummy) {
            for (int i = 0; i < REPETICIONES_POR_PRUEBA; i++) {
                multiplicar_matrices_mpi_scatter(A_dummy, B_dummy, C_dummy, tamanio_matriz);
                multiplicar_matrices_mpi_broadcast(A_dummy, B_dummy, C_dummy, tamanio_matriz);
            }
            liberar_matriz(A_dummy);
            liberar_matriz(B_dummy);
            liberar_matriz(C_dummy);
        }
    }

    return resultado;
}

void ejecutar_benchmark_completo(DatasetRendimiento* dataset) {
    if (dataset == NULL) return;

    int rango;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);

    if (rango == 0) {
        printf("\n INICIANDO BENCHMARK COMPLETO - SEMANA 3\n");
        printf("==========================================\n");
        printf("Tamaños de matriz: ");
        for (int i = 0; i < dataset->num_tamanios; i++) {
            printf("%dx%d ", dataset->tamanios_matrices[i], dataset->tamanios_matrices[i]);
        }
        printf("\nNúmeros de procesos: ");
        for (int i = 0; i < dataset->num_procesos; i++) {
            printf("%d ", dataset->procesos_probados[i]);
        }
        printf("\nRepeticiones por prueba: %d\n", REPETICIONES_POR_PRUEBA);
        printf("==========================================\n");
    }

    for (int i = 0; i < dataset->num_tamanios; i++) {
        for (int j = 0; j < dataset->num_procesos; j++) {
            ResultadoRendimiento res = medir_rendimiento_single(
                dataset->tamanios_matrices[i],
                dataset->procesos_probados[j]);

            if (rango == 0 && dataset->num_resultados < (MAX_TAMANIOS * MAX_PROCESOS)) {
                dataset->resultados[dataset->num_resultados++] = res;
            }

#ifdef __linux__
            sleep(1);
#else
            Sleep(1000);
#endif
        }
    }

    if (rango == 0) {
        printf("\n BENCHMARK COMPLETADO: %d mediciones realizadas\n", dataset->num_resultados);
    }
}

// ============================================================================
// GENERACIÓN DE REPORTES
// ============================================================================

void generar_reporte_rendimiento(const DatasetRendimiento* dataset) {
    if (dataset == NULL || dataset->num_resultados == 0) {
        printf("No hay datos para generar reporte\n");
        return;
    }

    printf("\n INFORME DE RENDIMIENTO - SEMANA 3\n");
    printf("====================================\n");

    for (int i = 0; i < dataset->num_tamanios; i++) {
        int tamanio = dataset->tamanios_matrices[i];
        printf("\n--- MATRIZ %dx%d ---\n", tamanio, tamanio);
        printf("Procesos | Scatter Speedup | Broadcast Speedup | Scatter Eff%% | Broadcast Eff%%\n");
        printf("---------|-----------------|-------------------|--------------|---------------\n");

        for (int j = 0; j < dataset->num_procesos; j++) {
            int procesos = dataset->procesos_probados[j];

            for (int k = 0; k < dataset->num_resultados; k++) {
                const ResultadoRendimiento* res = &dataset->resultados[k];
                if (res->tamanio_matriz == tamanio && res->num_procesos == procesos) {
                    printf("%8d | %15.2fx | %17.2fx | %12.1f%% | %14.1f%%\n",
                           procesos, res->speedup_scatter, res->speedup_broadcast,
                           res->eficiencia_scatter, res->eficiencia_broadcast);
                    break;
                }
            }
        }
    }

    analizar_escalabilidad(dataset);
    recomendar_configuracion(dataset);
}

void exportar_datos_csv(const DatasetRendimiento* dataset, const char* nombre_archivo) {
    if (dataset == NULL || nombre_archivo == NULL || dataset->num_resultados == 0) return;

    FILE* archivo = fopen(nombre_archivo, "w");
    if (archivo == NULL) {
        perror("Error al abrir archivo CSV");
        return;
    }

    fprintf(archivo, "Tamanio,Procesos,TiempoSecuencial,TiempoScatter,TiempoBroadcast,");
    fprintf(archivo, "SpeedupScatter,SpeedupBroadcast,EficienciaScatter,EficienciaBroadcast,");
    fprintf(archivo, "CorrectoScatter,CorrectoBroadcast\n");

    for (int i = 0; i < dataset->num_resultados; i++) {
        const ResultadoRendimiento* res = &dataset->resultados[i];
        fprintf(archivo, "%d,%d,%.6f,%.6f,%.6f,%.3f,%.3f,%.2f,%.2f,%d,%d\n",
                res->tamanio_matriz, res->num_procesos,
                res->tiempo_secuencial, res->tiempo_scatter, res->tiempo_broadcast,
                res->speedup_scatter, res->speedup_broadcast,
                res->eficiencia_scatter, res->eficiencia_broadcast,
                res->correcto_scatter ? 1 : 0, res->correcto_broadcast ? 1 : 0);
    }

    fclose(archivo);
    printf(" Datos exportados a: %s\n", nombre_archivo);
}

// ============================================================================
// ANÁLISIS AVANZADO
// ============================================================================

void analizar_escalabilidad(const DatasetRendimiento* dataset) {
    if (dataset == NULL || dataset->num_resultados == 0) return;

    printf("\n📈 ANÁLISIS DE ESCALABILIDAD\n");
    printf("============================\n");

    for (int i = 0; i < dataset->num_tamanios; i++) {
        int tamanio = dataset->tamanios_matrices[i];
        printf("\nMatriz %dx%d:\n", tamanio, tamanio);

        double mejor_speedup_scatter = 0.0;
        double mejor_speedup_broadcast = 0.0;
        int procesos_optimos_scatter = 1;
        int procesos_optimos_broadcast = 1;

        for (int j = 0; j < dataset->num_procesos; j++) {
            int procesos = dataset->procesos_probados[j];

            for (int k = 0; k < dataset->num_resultados; k++) {
                const ResultadoRendimiento* res = &dataset->resultados[k];
                if (res->tamanio_matriz == tamanio && res->num_procesos == procesos) {
                    if (res->speedup_scatter > mejor_speedup_scatter) {
                        mejor_speedup_scatter = res->speedup_scatter;
                        procesos_optimos_scatter = procesos;
                    }
                    if (res->speedup_broadcast > mejor_speedup_broadcast) {
                        mejor_speedup_broadcast = res->speedup_broadcast;
                        procesos_optimos_broadcast = procesos;
                    }
                    break;
                }
            }
        }

        printf("  Scatter:   Mejor speedup %.2fx con %d procesos\n",
               mejor_speedup_scatter, procesos_optimos_scatter);
        printf("  Broadcast: Mejor speedup %.2fx con %d procesos\n",
               mejor_speedup_broadcast, procesos_optimos_broadcast);
    }
}

bool es_optimo_amdal(double speedup, int procesos) {
    if (procesos <= 1) return true;
    double max_teorico = 1.0 / (0.1 + 0.9 / procesos);
    return speedup >= (max_teorico * 0.8);
}

void recomendar_configuracion(const DatasetRendimiento* dataset) {
    if (dataset == NULL || dataset->num_resultados == 0) return;

    printf("\n RECOMENDACIONES DE CONFIGURACIÓN\n");
    printf("==================================\n");

    double mejor_eficiencia = 0.0;
    int mejor_tamanio = 0;
    int mejor_procesos = 1;
    const char* mejor_estrategia = "Scatter";

    for (int i = 0; i < dataset->num_resultados; i++) {
        const ResultadoRendimiento* res = &dataset->resultados[i];

        if (res->eficiencia_scatter > mejor_eficiencia && res->correcto_scatter) {
            mejor_eficiencia = res->eficiencia_scatter;
            mejor_tamanio = res->tamanio_matriz;
            mejor_procesos = res->num_procesos;
            mejor_estrategia = "Scatter";
        }

        if (res->eficiencia_broadcast > mejor_eficiencia * 1.1 && res->correcto_broadcast) {
            mejor_eficiencia = res->eficiencia_broadcast;
            mejor_tamanio = res->tamanio_matriz;
            mejor_procesos = res->num_procesos;
            mejor_estrategia = "Broadcast";
        }
    }

    printf("Configuración recomendada:\n");
    printf("  • Tamaño de matriz: %dx%d\n", mejor_tamanio, mejor_tamanio);
    printf("  • Número de procesos: %d\n", mejor_procesos);
    printf("  • Estrategia MPI: %s\n", mejor_estrategia);
    printf("  • Eficiencia estimada: %.1f%%\n", mejor_eficiencia);

    printf("\nRecomendaciones generales:\n");
    printf("  • Para matrices pequeñas (< 128x128): Usar 2-4 procesos\n");
    printf("  • Para matrices medianas (128-512): Usar 4-8 procesos\n");
    printf("  • Para matrices grandes (> 512): Usar 8+ procesos\n");
    printf("  • Scatter es mejor para distribución de memoria\n");
    printf("  • Broadcast es mejor cuando la comunicación es eficiente\n");
}

void identificar_cuello_botella(const DatasetRendimiento* dataset) {
    if (dataset == NULL || dataset->num_resultados == 0) return;

    printf("\n IDENTIFICACIÓN DE CUELLOS DE BOTELLA\n");
    printf("======================================\n");

    for (int i = 0; i < dataset->num_tamanios; i++) {
        int tamanio = dataset->tamanios_matrices[i];

        for (int j = 1; j < dataset->num_procesos; j++) {
            int procesos_actual = dataset->procesos_probados[j];
            int procesos_anterior = dataset->procesos_probados[j - 1];

            ResultadoRendimiento res_actual = {0};
            ResultadoRendimiento res_anterior = {0};

            for (int k = 0; k < dataset->num_resultados; k++) {
                const ResultadoRendimiento* res = &dataset->resultados[k];
                if (res->tamanio_matriz == tamanio) {
                    if (res->num_procesos == procesos_actual) res_actual = *res;
                    if (res->num_procesos == procesos_anterior) res_anterior = *res;
                }
            }

            if (res_actual.tiempo_scatter > 0 && res_anterior.tiempo_scatter > 0) {
                double mejora = res_anterior.tiempo_scatter / res_actual.tiempo_scatter;
                double mejora_teorica = (double)procesos_actual / procesos_anterior;

                if (mejora < mejora_teorica * 0.7) {
                    printf("⚠ Cuello de botella en matriz %dx%d al pasar de %d a %d procesos\n",
                           tamanio, tamanio, procesos_anterior, procesos_actual);
                    printf("   Mejora real: %.2fx, Mejora teórica: %.2fx\n", mejora, mejora_teorica);
                }
            }
        }
    }
}