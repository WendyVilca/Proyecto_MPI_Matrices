# ============================================================================
# CONFIGURACIÓN DE COMPILACIÓN - SEMANA 2 + SEMANA 3
# ============================================================================

CC = mpicc
CFLAGS = -Wall -Wextra -Wpedantic -O2 -std=c11
LDFLAGS = -lm
TARGET = matrix_multiply
PERF_TARGET = performance_test

SRC_DIR = src
SOURCES = $(SRC_DIR)/main.c $(SRC_DIR)/matrix_ops.c $(SRC_DIR)/mpi_ops.c
PERF_SOURCES = $(SOURCES) $(SRC_DIR)/performance_analysis.c

# ============================================================================
# REGLAS PRINCIPALES
# ============================================================================

$(TARGET): $(SOURCES)
	@echo "Compilando proyecto Semana 2 - MPI Paralelo (C11)..."
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(LDFLAGS)
	@echo "Ejecutable creado: $(TARGET)"

$(PERF_TARGET): $(PERF_SOURCES)
	@echo "Compilando proyecto Semana 3 - Análisis de Rendimiento..."
	$(CC) $(CFLAGS) -o $(PERF_TARGET) $(PERF_SOURCES) $(LDFLAGS)
	@echo "Ejecutable de análisis de rendimiento creado: $(PERF_TARGET)"

# ============================================================================
# REGLAS DE PRUEBA Y VERIFICACIÓN - SEMANA 2
# ============================================================================

clean:
	rm -f $(TARGET) $(PERF_TARGET)

run: $(TARGET)
	@echo "Ejecutando versión paralela Semana 2 con 4 procesos..."
	mpirun -np 4 ./$(TARGET)

run-large: $(TARGET)
	@echo "Ejecutando con matriz grande (256x256) y 4 procesos..."
	mpirun -np 4 ./$(TARGET) 256

test-comparison: $(TARGET)
	@echo "Ejecutando pruebas de comparación de estrategias MPI..."
	@echo "=== Matriz pequeña (8x8) ==="
	mpirun -np 2 ./$(TARGET) 8
	@echo "=== Matriz mediana (64x64) ==="
	mpirun -np 4 ./$(TARGET) 64
	@echo "=== Matriz grande (128x128) ==="
	mpirun -np 4 ./$(TARGET) 128

test-scaling: $(TARGET)
	@echo "Probando escalado MPI con diferentes números de procesos..."
	@echo "=== 2 procesos ==="
	mpirun -np 2 ./$(TARGET) 128
	@echo "=== 4 procesos ==="
	mpirun -np 4 ./$(TARGET) 128
	@echo "=== 8 procesos ==="
	mpirun -np 8 ./$(TARGET) 128

valgrind-mpi: $(TARGET)
	@echo "Ejecutando valgrind para detección de fugas de memoria en MPI..."
	mpirun -np 2 valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) 8

benchmark: $(TARGET)
	@echo "Ejecutando benchmark completo..."
	@echo "=== Benchmark 64x64 ==="
	mpirun -np 4 ./$(TARGET) 64
	@echo "=== Benchmark 128x128 ==="
	mpirun -np 4 ./$(TARGET) 128
	@echo "=== Benchmark 256x256 ==="
	mpirun -np 4 ./$(TARGET) 256

# ============================================================================
# REGLAS DE PRUEBAS DE RENDIMIENTO - SEMANA 3
# ============================================================================

performance: $(PERF_TARGET)
	@echo "Herramientas de análisis de rendimiento compiladas"

run-performance: $(PERF_TARGET)
	@echo "Ejecutando pruebas de rendimiento completas..."
	@if [ -f "scripts/run_performance_tests.sh" ]; then \
		chmod +x scripts/run_performance_tests.sh; \
		./scripts/run_performance_tests.sh; \
	else \
		echo "Script de pruebas de rendimiento no encontrado, ejecutando pruebas básicas..."; \
		echo "=== Prueba de Escalabilidad Fuerte ==="; \
		mpirun -np 1 ./$(PERF_TARGET) 64; \
		mpirun -np 2 ./$(PERF_TARGET) 64; \
		mpirun -np 4 ./$(PERF_TARGET) 64; \
		echo "=== Prueba de Tamaño de Matriz ==="; \
		mpirun -np 4 ./$(PERF_TARGET) 32; \
		mpirun -np 4 ./$(PERF_TARGET) 64; \
		mpirun -np 4 ./$(PERF_TARGET) 128; \
	fi

plot-results:
	@echo "Generando gráficas de rendimiento..."
	@if [ -f "scripts/plot_results.py" ]; then \
		mkdir -p performance_data; \
		python3 scripts/plot_results.py performance_data/latest_results.csv 2>/dev/null || echo "No se encontraron datos CSV para graficar"; \
	else \
		echo "Script de gráficas no encontrado en scripts/plot_results.py"; \
	fi

# Prueba específica del análisis de rendimiento
test-performance: $(PERF_TARGET)
	@echo "Ejecutando pruebas específicas de análisis de rendimiento..."
	mpirun -np 4 ./$(PERF_TARGET) 64

clean-performance:
	rm -f $(PERF_TARGET)
	rm -rf performance_data/*.csv performance_data/*.png

full-benchmark: clean performance run-performance
	@echo "Benchmark completo finalizado"

quick-test: $(PERF_TARGET)
	@echo "Ejecutando prueba rápida de rendimiento..."
	mpirun -np 4 ./$(PERF_TARGET) 64

strong-scaling: $(PERF_TARGET)
	@echo "Ejecutando análisis de escalabilidad fuerte..."
	@echo "=== 1 proceso ==="
	mpirun -np 1 ./$(PERF_TARGET) 128
	@echo "=== 2 procesos ==="
	mpirun -np 2 ./$(PERF_TARGET) 128
	@echo "=== 4 procesos ==="
	mpirun -np 4 ./$(PERF_TARGET) 128
	@echo "=== 8 procesos ==="
	mpirun -np 8 ./$(PERF_TARGET) 128

weak-scaling: $(PERF_TARGET)
	@echo "Ejecutando análisis de escalabilidad débil..."
	@echo "=== 1 proceso - 64x64 ==="
	mpirun -np 1 ./$(PERF_TARGET) 64
	@echo "=== 2 procesos - 90x90 ==="
	mpirun -np 2 ./$(PERF_TARGET) 90
	@echo "=== 4 procesos - 128x128 ==="
	mpirun -np 4 ./$(PERF_TARGET) 128
	@echo "=== 8 procesos - 181x181 ==="
	mpirun -np 8 ./$(PERF_TARGET) 181

# ============================================================================
# REGLAS DE DESARROLLO Y UTILIDAD
# ============================================================================

info:
	@echo "PROYECTO MPI MATRICES - SEMANAS 2 Y 3"
	@echo "Ejecutable principal: $(TARGET)"
	@echo "Ejecutable de análisis: $(PERF_TARGET)"
	@echo "Banderas de compilación: $(CFLAGS) $(LDFLAGS)"
	@echo ""
	@echo "CARACTERÍSTICAS SEMANA 2:"
	@echo "  - Dos estrategias MPI: Scatter/Gather y Broadcast"
	@echo "  - Comparación de rendimiento y análisis de speedup"
	@echo "  - Verificación numérica"
	@echo "  - Manejo robusto de errores MPI"
	@echo ""
	@echo "CARACTERÍSTICAS SEMANA 3:"
	@echo "  - Análisis de rendimiento automatizado"
	@echo "  - Pruebas de escalabilidad fuerte y débil"
	@echo "  - Generación de reportes y gráficas"
	@echo "  - Recomendaciones de configuración óptima"

all: $(TARGET) $(PERF_TARGET)
	@echo "Todos los objetivos compilados exitosamente"

help:
	@echo "Objetivos disponibles:"
	@echo "  all              - Compilar todos los objetivos"
	@echo "  clean            - Eliminar ejecutables"
	@echo "  run              - Ejecutar prueba básica (Semana 2)"
	@echo "  performance      - Compilar análisis de rendimiento (Semana 3)"
	@echo "  run-performance  - Ejecutar pruebas de rendimiento completas"
	@echo "  quick-test       - Prueba rápida de rendimiento"
	@echo "  strong-scaling   - Análisis de escalabilidad fuerte"
	@echo "  weak-scaling     - Análisis de escalabilidad débil"
	@echo "  plot-results     - Generar gráficas de rendimiento"
	@echo "  full-benchmark   - Suite completa de benchmarks"
	@echo "  info             - Mostrar información del proyecto"
	@echo "  help             - Mostrar este mensaje de ayuda"

.PHONY: clean run run-large test-comparison test-scaling valgrind-mpi benchmark
.PHONY: performance run-performance plot-results clean-performance full-benchmark
.PHONY: quick-test strong-scaling weak-scaling info all help