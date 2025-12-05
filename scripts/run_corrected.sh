#!/bin/bash

echo "=== PRUEBAS DE RENDIMIENTO - VERSIÓN CORREGIDA ==="
echo "Creando directorio de resultados..."
mkdir -p performance_data

echo ""
echo "1. ESCALABILIDAD FUERTE - Matriz 128x128"
echo "========================================="

for procesos in 1 2 4; do
    echo " Ejecutando con $procesos procesos..."
    mpirun -np $procesos ./performance_test 128 > "performance_data/fuerte_${procesos}procs.txt" 2>&1
    echo "    Completado"
    sleep 1
done

echo ""
echo "2. ANÁLISIS POR TAMAÑO - 4 procesos"
echo "==================================="

for tamanio in 64 128 256; do
    echo " Ejecutando matriz ${tamanio}x${tamanio}..."
    mpirun -np 4 ./performance_test $tamanio > "performance_data/tamano_${tamanio}.txt" 2>&1
    echo "    Completado"
    sleep 1
done

echo ""
echo "3. GENERANDO REPORTE..."
echo "======================"

{
    echo "REPORTE DE PRUEBAS"
    echo "=================="
    echo "Fecha: $(date)"
    echo ""
    echo "PRUEBAS EJECUTADAS:"
    echo "- Escalabilidad fuerte: 1, 2, 4 procesos con matriz 128x128"
    echo "- Análisis por tamaño: 64x64, 128x128, 256x256 con 4 procesos"
    echo ""
    echo "ARCHIVOS:"
    ls -1 performance_data/*.txt
} > performance_data/reporte_final.txt

echo "¡Todas las pruebas completadas!"
echo " Resultados en: performance_data/"
ls -la performance_data/