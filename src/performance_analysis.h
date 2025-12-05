#ifndef PERFORMANCE_ANALYSIS_H
#define PERFORMANCE_ANALYSIS_H
#include <stdbool.h>

// ============================================================================
// CONFIGURACIÓN DE ANÁLISIS DE RENDIMIENTO
// ============================================================================

#define MAX_TAMANIOS 10
#define MAX_PROCESOS 8
#define REPETICIONES_POR_PRUEBA 1
#define TOLERANCIA_VERIFICACION 1e-9

// ============================================================================
// ESTRUCTURAS PARA DATOS DE RENDIMIENTO
// ============================================================================

typedef struct {
    int tamanio_matriz;
    int num_procesos;
    double tiempo_secuencial;
    double tiempo_scatter;
    double tiempo_broadcast;
    double speedup_scatter;
    double speedup_broadcast;
    double eficiencia_scatter;
    double eficiencia_broadcast;
    bool correcto_scatter;
    bool correcto_broadcast;
} ResultadoRendimiento;

typedef struct {
    ResultadoRendimiento resultados[MAX_TAMANIOS * MAX_PROCESOS];
    int num_resultados;
    int tamanios_matrices[MAX_TAMANIOS];
    int num_tamanios;
    int procesos_probados[MAX_PROCESOS];
    int num_procesos;
} DatasetRendimiento;

// ============================================================================
// FUNCIONES DE ANÁLISIS DE RENDIMIENTO - SEMANA 3
// ============================================================================

void inicializar_dataset_rendimiento(DatasetRendimiento* dataset);
void agregar_tamanio_matriz(DatasetRendimiento* dataset, int tamanio);
void agregar_numero_procesos(DatasetRendimiento* dataset, int procesos);

ResultadoRendimiento medir_rendimiento_single(int tamanio_matriz, int num_procesos);
void ejecutar_benchmark_completo(DatasetRendimiento* dataset);

void generar_reporte_rendimiento(const DatasetRendimiento* dataset);
void exportar_datos_csv(const DatasetRendimiento* dataset, const char* nombre_archivo);
void analizar_escalabilidad(const DatasetRendimiento* dataset);

// ============================================================================
// FUNCIONES DE ANÁLISIS ESTADÍSTICO
// ============================================================================

double calcular_speedup(double tiempo_secuencial, double tiempo_paralelo);
double calcular_eficiencia(double speedup, int num_procesos);
double calcular_desviacion_estandar(const double* tiempos, int n);
double calcular_media(const double* datos, int n);

// ============================================================================
// FUNCIONES DE UTILIDAD
// ============================================================================

bool es_optimo_amdal(double speedup, int procesos);
void identificar_cuello_botella(const DatasetRendimiento* dataset);
void recomendar_configuracion(const DatasetRendimiento* dataset);

#endif