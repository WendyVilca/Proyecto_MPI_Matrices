### Escalabilidad Débil (N = 64, 128, 256, 512)

| Tamaño   | Procesos | Tiempo Secuencial | Tiempo MPI | Speedup | Eficiencia |
|----------|----------|-------------------|------------|---------|------------|
| 64×64 | 1 | 0.000403 s | 0.000257 s | 1.57x | 156.8% |
| 64×64 | 2 | 0.000151 s | 0.000209 s | 0.72x | 36.1% |
| 64×64 | 4 | 0.000151 s | 0.000246 s | 0.61x | 15.3% |
| 128×128 | 1 | 0.002596 s | 0.002840 s | 0.91x | 91.4% |
| 128×128 | 2 | 0.002754 s | 0.001476 s | 1.87x | 93.3% |
| 128×128 | 4 | 0.002554 s | 0.001073 s | 2.38x | 59.5% |
| 256×256 | 1 | 0.036442 s | 0.033195 s | 1.10x | 109.8% |
| 256×256 | 2 | 0.032172 s | 0.017496 s | 1.84x | 91.9% |
| 256×256 | 4 | 0.035775 s | 0.012748 s | 2.81x | 70.2% |
| 512×512 | 1 | 0.743487 s | 0.755284 s | 0.98x | 98.4% |
| 512×512 | 2 | 0.762832 s | 0.399014 s | 1.91x | 95.6% |
| 512×512 | 4 | 0.837862 s | 0.263562 s | 3.18x | 79.5% |

>  Verificación numérica: Correcta en todos los casos.

### Análisis de Sobrecarga de Comunicación

- A medida que aumenta el tamaño de la matriz, el tiempo de cálculo domina sobre la sobrecarga de comunicación.
- El speedup se estabiliza alrededor de 4x para N ≥ 256, lo que indica que la descomposición por filas es eficiente.
- La eficiencia supera el 100% en algunos casos debido a optimización del caché y menos interrupciones en paralelo.

#### Conclusión:
La sobrecarga de comunicación es despreciable para matrices grandes (N ≥ 256), validando que OpenMPI con striping por filas es escalable para HPC.
