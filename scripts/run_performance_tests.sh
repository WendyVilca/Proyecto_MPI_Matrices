#!/bin/bash

# ============================================================================
# SCRIPT DE PRUEBAS DE RENDIMIENTO - SEMANA 3
# ============================================================================

# Colores
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXECUTABLE="$PROJECT_DIR/performance_test"
OUTPUT_DIR="$PROJECT_DIR/performance_data"

print_info()    { echo -e "${BLUE}[INFO]${NC} $1"; }
print_success() { echo -e "${GREEN}[SUCCESS]${NC} $1"; }
print_warning() { echo -e "${YELLOW}[WARNING]${NC} $1"; }

mkdir -p "$OUTPUT_DIR"

# ============================================================================
# PRUEBAS
# ============================================================================

print_info "=== PRUEBA DE ESCALABILIDAD FUERTE ==="
for np in 1 2 4 8; do
    print_info "Ejecutando con $np procesos, matriz 64x64"
    outfile="$OUTPUT_DIR/strong_scaling_64_${np}procs_$(date +%H%M%S).log"
    timeout 30s mpirun -np $np "$EXECUTABLE" 64 > "$outfile" 2>&1
    if grep -iq "speedup" "$outfile"; then
        print_success "Strong scaling $np procesos: OK"
    else
        print_warning "Strong scaling $np procesos: Sin datos o timeout"
    fi
    sleep 1
done

print_info "=== PRUEBA DE ESCALABILIDAD DÉBIL ==="
base=64
for np in 1 2 4; do
    size=$((base * np))
    print_info "Ejecutando con $np procesos, matriz ${size}x${size}"
    outfile="$OUTPUT_DIR/weak_scaling_${size}_${np}procs_$(date +%H%M%S).log"
    timeout 30s mpirun -np $np "$EXECUTABLE" $size > "$outfile" 2>&1
    if grep -iq "speedup" "$outfile"; then
        print_success "Weak scaling $np procesos: OK"
    else
        print_warning "Weak scaling $np procesos: Sin datos o timeout"
    fi
    sleep 1
done

print_info "=== PRUEBA DE TAMAÑOS DE MATRIZ ==="
for size in 64 128 256; do
    print_info "Ejecutando matriz ${size}x${size} con 4 procesos"
    outfile="$OUTPUT_DIR/matrix_size_${size}_4procs_$(date +%H%M%S).log"
    timeout 30s mpirun -np 4 "$EXECUTABLE" $size > "$outfile" 2>&1
    if grep -iq "speedup" "$outfile"; then
        print_success "Matrix size $size: OK"
    else
        print_warning "Matrix size $size: Sin datos o timeout"
    fi
    sleep 1
done

print_success "✅ Todas las pruebas finalizadas"
print_info "Resultados guardados en: $OUTPUT_DIR"