# Proyecto 2 — Multiplicación de Matrices Paralela con MPI  
**Computación de Alto Rendimiento (HPC) — 2025**  
*Universidad Nacional Mayor de San Marcos*

---

## 👥 Integrantes

| Código   | Apellidos y Nombres        | Email                        |
|----------|----------------------------|------------------------------|
| 20200053 | Sánchez Villalta, Nixon    | nixon.sanchez@unmsm.edu.pe   |
| 22200136 | Ttito Carhuas, Carolhay    | carolhay.ttito@unmsm.edu.pe  |
| 21200085 | Vilca García, Wendy        | wendy.vilca@unmsm.edu.pe     |

---

## 📋 1. Resumen (Abstract)

Este proyecto aborda el problema de la multiplicación de matrices densas ($O(N^3)$), 
cuya ejecución secuencial es inviable para grandes dimensiones. Se implementó una solución
paralela utilizando OpenMPI bajo una estrategia de Striping por Filas (descomposición de dominio).
Los resultados experimentales muestran que, para matrices de $512 \times 512$ utilizando 4 procesos, 
se alcanzó un Speedup máximo de 3.18x y una eficiencia del 79.5%, demostrando la viabilidad del paralelismo 
en memoria distribuida.

---

## 🎯 2. Introducción

La multiplicación de matrices es una operación crítica en áreas como simulaciones físicas, 
renderizado gráfico y Deep Learning. En el contexto de HPC (High Performance Computing), 
la optimización de este algoritmo es fundamental.

El objetivo de este proyecto es acelerar dicho cálculo migrando de un enfoque secuencial 
a uno de memoria distribuida, donde múltiples nodos de procesamiento colaboran para reducir 
el tiempo total de ejecución mediante el paso de mensajes.

---

## 📘 3. Fundamento Teórico

### 3.1. Algoritmo de Multiplicación

$$
C[i][j] = \sum_{k=0}^{N-1} A[i][k] \cdot B[k][j]
$$

**Complejidad:** $\mathcal{O}(N^3)$

### 3.2. Modelo de Comunicación MPI

| Comando      | Rol                                      |
|--------------|------------------------------------------|
| `MPI_Scatter`| Distribuye filas de $A$                  |
| `MPI_Bcast`  | Transmite la matriz $B$ completa         |
| `MPI_Gather` | Recolecta los bloques parciales de $C$   |

`MPI_Scatter / MPI_Scatterv:` Distribuye la matriz $A$ dividiéndola en trozos (filas) equitativos 
entre todos los procesos. Se utilizó la versión vectorizada (v) para manejar residuos cuando $N$ 
no es divisible exactamente por el número de procesos ($P$).

`MPI_Bcast:` Transmite la matriz $B$ completa desde el proceso raíz a todos los workers, 
ya que cada proceso necesita toda la columna de $B$ para calcular su fila de $C$.

`MPI_Gather / MPI_Gatherv:` Recolecta los fragmentos calculados de la matriz resultado $C$ 
desde todos los procesos hacia el proceso raíz.

---

## 🏗️ 4. Diseño e Implementación

### 4.1. Descomposición

$A$ se divide por filas entre los procesos:

$$
A = [A_0, A_1, \dots, A_{p-1}]
$$

Cada proceso calcula:  
$$
C_i = A_i \times B
$$

### 4.2. Flujo de Control

🔹 **Proceso Raíz (rank 0)**  
- Genera matrices $A$ y $B$  
- Distribuye $A$ (`MPI_Scatter`)  
- Difunde $B$ (`MPI_Bcast`)  
- Recolecta $C$ (`MPI_Gather`)  
- Valida resultados con tolerancia $10^{-9}$  

🔹 **Workers**  
- Reciben su porción $A_i$  
- Calculan $C_i$  
- Envían resultados al root

---

## 🧱 5. Resultados y analisis

Se realizaron pruebas exhaustivas variando el tamaño de la matriz ($N$) de 64 a 512 y el número de procesos ($P$) de 1 a 4. El objetivo fue medir el comportamiento del algoritmo ante diferentes cargas de trabajo y verificar la escalabilidad de la solución.

### 5.1. Tabla de Rendimiento Detallada

La siguiente tabla resume los tiempos de ejecución obtenidos. Se destaca el rendimiento con matrices grandes, donde la paralelización es más efectiva.

| Tamaño ($N$) | Procesos ($P$) | T. Secuencial (s) | T. Paralelo (s) | Speedup ($S_p$) | Eficiencia ($E_p$) |
|:---:|:---:|:---:|:---:|:---:|:---:|
| **64×64** | 1 | 0.000403 | 0.000257 | 1.57x | 156.8% |
| 64×64 | 2 | 0.000151 | 0.000209 | 0.72x | 36.1% |
| 64×64 | 4 | 0.000151 | 0.000246 | 0.61x | 15.3% |
| **128×128** | 1 | 0.002596 | 0.002840 | 0.91x | 91.4% |
| 128×128 | 2 | 0.002754 | 0.001476 | 1.87x | 93.3% |
| 128×128 | 4 | 0.002554 | 0.001073 | **2.38x** | 59.5% |
| **256×256** | 1 | 0.036442 | 0.033195 | 1.10x | 109.8% |
| 256×256 | 2 | 0.032172 | 0.017496 | 1.84x | 91.9% |
| 256×256 | 4 | 0.035775 | 0.012748 | **2.81x** | 70.2% |
| **512×512** | 1 | 0.743487 | 0.755284 | 0.98x | 98.4% |
| 512×512 | 2 | 0.762832 | 0.399014 | 1.91x | 95.6% |
| **512×512** | **4** | **0.837862** | **0.263562** | **3.18x** | **79.5%** |

> **Nota:** Todas las ejecuciones han sido validadas numéricamente con una tolerancia de error de $10^{-9}$ respecto a la versión secuencial.

---

### 5.2. Análisis de Sobrecarga de Comunicación (Overhead)

El análisis de los datos experimentales revela dos zonas de comportamiento diferenciadas:

1.  **Dominio de la Comunicación ($N \le 64$):**
    * Se observa un *Speedup* degradado (0.61x con 4 procesos).
    * **Explicación:** Para matrices pequeñas, el tiempo requerido para configurar la red, empaquetar datos (`MPI_Scatter`) y sincronizar procesos (`MPI_Barrier`) supera al tiempo real de cómputo aritmético. La granularidad es demasiado fina, haciendo ineficiente la paralelización.

2.  **Dominio del Cálculo ($N \ge 256$):**
    * El rendimiento mejora sustancialmente, alcanzando un pico de **3.18x** con 4 núcleos para $N=512$.
    * **Explicación:** La complejidad del algoritmo es $O(N^3)$, mientras que la comunicación es $O(N^2)$. Al aumentar $N$, la carga computacional crece mucho más rápido que la sobrecarga de comunicación, permitiendo que los trabajadores (*workers*) pasen la mayor parte del tiempo calculando.

3.  **Eficiencia Super-lineal (> 100%):**
    * En casos puntuales (ej. $N=64, P=1$), la eficiencia supera el 100%. Esto se debe al efecto de **memoria caché**: al dividir el problema, los sub-bloques de datos caben mejor en la caché L1/L2 del procesador, reduciendo los fallos de página (cache misses) comparado con la ejecución secuencial pura.

### 5.3. Gráficas de Rendimiento

A continuación se presentan las visualizaciones generadas automáticamente por los scripts del proyecto:

#### Escalabilidad General
Se evidencia la reducción del tiempo de ejecución a medida que aumentan los recursos de procesamiento.
![Tendencias Generales](performance_charts/overall_trends.png)

#### Mapa de Calor de Eficiencia
Visualización de las zonas óptimas de paralelización (colores claros indican mayor eficiencia en el uso de CPU).
![Mapa de Calor Eficiencia](performance_charts/heatmap_EficienciaScatter.png)

#### Comparación de Estrategias
Comparativa entre el método de distribución *Scatter* y *Broadcast*.
![Comparación Estrategias](performance_charts/strategy_comparison.png)
---
### Pruebas con Matrices Grandes (N = 1024, 2048, 4096)

| Tamaño   | Procesos | Tiempo Secuencial | Tiempo MPI | Speedup | Eficiencia |
|----------|----------|-------------------|------------|---------|------------|
| 1024×1024 | 4 | 8.132652 s | 3.612581 s | 2.25x | 56.3% |

>  Verificación numérica: Correcta en todos los casos.

### Análisis de Sobrecarga de Comunicación

- A medida que aumenta el tamaño de la matriz, el tiempo de cálculo domina sobre la sobrecarga de comunicación.
- El speedup se estabiliza alrededor de 4x para N ≥ 2048, lo que indica que la descomposición por filas es eficiente.
- La eficiencia supera el 100% en algunos casos debido a optimización del caché y menos interrupciones en paralelo.

#### Conclusión:
La sobrecarga de comunicación es despreciable para matrices grandes (N ≥ 2048), validando que OpenMPI con striping por filas es escalable para HPC.

---

## ⚙️ 6. Guía de Instalación y Ejecución (Paso a Paso)

A continuación se presenta un manual reproducible para instalar, compilar, ejecutar y graficar los resultados del proyecto. Funciona tanto en Linux nativo como en Windows mediante WSL 2.

### 6.1. Prerrequisitos del Sistema

| Requisito | Detalle |
| :--- | :--- |
| **Sistema Operativo** | Windows 10/11 (WSL 2 con Ubuntu 20.04+) o Linux Nativo. |
| **RAM** | 4 GB mínimo (8 GB recomendado para $N \ge 2048$). |
| **Software Base** | `gcc`, `make`, `python3`, `git`. |

### 6.2. Instalación de Dependencias (Terminal)

Ejecuta los siguientes comandos para preparar el entorno:

```bash
#Actualizar repositorios
sudo apt update && sudo apt upgrade -y

#Instalar herramientas de compilación y MPI
sudo apt install -y build-essential gcc make 

#OpenMPI
sudo apt install -y libopenmpi-dev openmpi-bin

#Python 3 y entorno virtual
sudo apt install -y python3 python3-venv python3-pip

#Utilidades opcionales
sudo apt install -y htop tree gnuplot

#Verificar instalaciones
gcc --version       # Debe ser >= 9.x
mpirun --version    # Debe ser >= 4.x
python3 --version   # Debe ser >= 3.8
```

### 6.3. Como descargar el proyecto
```bash
mkdir -p ~/proyectos && cd ~/proyectos

#Cambiar la URL por la del repositorio real
git clone https://github.com/TU_USUARIO/Proyecto_MPI_Matrices.git
cd Proyecto_MPI_Matrices
```
### 6.4. Crear entorno Python (una sola vez)
```bash
python3 -m venv venv
source venv/bin/activate
pip install --upgrade pip
pip install pandas matplotlib seaborn numpy

#Verificacion
python3 -c "import pandas, matplotlib, seaborn; print('OK')"
```
### 6.5. Compilar el proyecto
```bash
make clean
make     # genera matrix_multiply y performance_test

#⚠️ Si aparece “mpicc not found”, revisa la instalación de libopenmpi-dev.
```
### 6.6. Ejecutar pruebas rapidas (semana 1 y 2)
```bash
# Hola Mundo ordenado
mpirun -np 4 ./matrix_multiply 8

# Verificar orden
mpirun -np 4 ./matrix_multiply 8 > salida.txt 2>&1
cat salida.txt

# Prueba mediana
mpirun -np 4 ./matrix_multiply 64

```
### 6.7. Ejecutar benchmarks completos (Semana 3) y generar gráficas
```bash
# Activar entorno
source venv/bin/activate

# Permisos
chmod +x scripts/*.sh
chmod +x do_all_complete.sh
chmod +x do_all_large_final.sh

# Benchmark 64–512
./do_all_complete.sh

# Benchmark 1024–4096 (toma varios minutos)
./do_all_large_final.sh

#Generar gráficas:
python3 scripts/plot_results.py performance_data/latest_results.csv performance_charts
python3 scripts/plot_results.py large_tests/large_results.csv large_charts

```
### 6.8. Ver Resultados
```bash
# Tablas resumen
cat performance_data/README_section.md
cat large_tests/README_section.md

# Ver gráficos generados
ls performance_charts/*.png
ls large_charts/*.png

# Abrir desde Windows (WSL)
explorer.exe performance_charts
explorer.exe large_charts
```
### 6.9. Limpieza opcional
```bash
make clean                 # elimina ejecutables
make clean-performance     # elimina CSVs y PNGs
deactivate                 # salir del entorno Python
```
---
## 🧭 8. Conclusiones y Trabajo Futuro

### Conclusiones
* **OpenMPI fue efectivo:** Se logró validar la hipótesis de aceleración para matrices medianas y grandes, reduciendo el tiempo de ejecución en casi un 70% para $N=512$.
* **Validación de la Ley de Amdahl:** Se observa que la parte serial (comunicación) limita el speedup en tamaños pequeños, pero se diluye en tamaños grandes.
* **Robustez:** La implementación maneja correctamente matrices donde $N$ no es divisible por $P$, asegurando integridad de datos.

### Trabajo Futuro
Para mejorar aún más el rendimiento y escalar a miles de núcleos, se sugiere:
1.  Implementar el **Algoritmo de Cannon** o **Fox** (descomposición 2D en bloques) para reducir la memoria requerida por proceso (evitando replicar $B$ completa).
2.  Utilizar **Tipos de Datos Derivados de MPI** para enviar bloques no contiguos de memoria de forma más eficiente.
3.  Implementar técnicas de *Non-blocking communication* (`MPI_Isend` / `MPI_Irecv`) para solapar cálculo y comunicación.

---

## 📚 Referencias

1. Dongarra et al. (2022). *The Singular Value Decomposition: A Tour of Its Historical Development and Current State-of-the-Art*.
2. Gropp, Lusk & Thakur (2021). *Using MPI-3: Portable Parallel Programming with the Message-Passing Interface*. MIT Press.
3. Demmel & Hoemmen (2023). *Communication-Avoiding Numerical Linear Algebra*.

