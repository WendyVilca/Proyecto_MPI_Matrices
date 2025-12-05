#!/usr/bin/env python3
"""
Script de generación de gráficas para análisis de rendimiento - Semana 3
"""

import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np
import sys
import os
from pathlib import Path

# Configuración de estilo
plt.style.use('seaborn-v0_8')
sns.set_palette("husl")

class PerformancePlotter:
    def __init__(self, output_dir):
        self.output_dir = Path(output_dir)
        self.output_dir.mkdir(exist_ok=True)

    def plot_strong_scaling(self, df, matrix_size):
        """Gráfica de escalabilidad fuerte"""
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(15, 6))

        # Filtrar datos para el tamaño de matriz específico
        data = df[df['Tamanio'] == matrix_size]

        if data.empty:
            print(f"No hay datos para matriz {matrix_size}")
            return

        # Gráfica de tiempos
        ax1.plot(data['Procesos'], data['TiempoSecuencial'], 'o-', label='Secuencial', linewidth=2)
        ax1.plot(data['Procesos'], data['TiempoScatter'], 's-', label='MPI Scatter', linewidth=2)
        ax1.plot(data['Procesos'], data['TiempoBroadcast'], '^-', label='MPI Broadcast', linewidth=2)
        ax1.set_xlabel('Número de Procesos')
        ax1.set_ylabel('Tiempo (segundos)')
        ax1.set_title(f'Escalabilidad Fuerte - Matriz {matrix_size}x{matrix_size}\nTiempos de Ejecución')
        ax1.legend()
        ax1.grid(True, alpha=0.3)

        # Gráfica de speedup
        ax2.plot(data['Procesos'], data['Procesos'], 'k--', label='Speedup Ideal', alpha=0.7)
        ax2.plot(data['Procesos'], data['SpeedupScatter'], 's-', label='Scatter Speedup', linewidth=2)
        ax2.plot(data['Procesos'], data['SpeedupBroadcast'], '^-', label='Broadcast Speedup', linewidth=2)
        ax2.set_xlabel('Número de Procesos')
        ax2.set_ylabel('Speedup')
        ax2.set_title(f'Escalabilidad Fuerte - Matriz {matrix_size}x{matrix_size}\nSpeedup')
        ax2.legend()
        ax2.grid(True, alpha=0.3)

        plt.tight_layout()
        plt.savefig(self.output_dir / f'strong_scaling_{matrix_size}.png', dpi=300, bbox_inches='tight')
        plt.close()

    def plot_weak_scaling(self, df):
        """Gráfica de escalabilidad débil"""
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(15, 6))

        # Calcular tamaño de problema por proceso
        df['ProblemaPorProceso'] = df['Tamanio'] * df['Tamanio'] / df['Procesos']

        # Gráfica de tiempos
        for procesos in df['Procesos'].unique():
            data = df[df['Procesos'] == procesos]
            ax1.plot(data['Tamanio'], data['TiempoScatter'], 'o-',
                     label=f'Scatter {procesos} procesos', linewidth=2)
            ax1.plot(data['Tamanio'], data['TiempoBroadcast'], 's--',
                     label=f'Broadcast {procesos} procesos', linewidth=2, alpha=0.7)

        ax1.set_xlabel('Tamaño de Matriz')
        ax1.set_ylabel('Tiempo (segundos)')
        ax1.set_title('Escalabilidad Débil - Tiempos de Ejecución')
        ax1.legend()
        ax1.grid(True, alpha=0.3)

        # Gráfica de eficiencia
        for procesos in df['Procesos'].unique():
            data = df[df['Procesos'] == procesos]
            ax2.plot(data['Tamanio'], data['EficienciaScatter'], 'o-',
                     label=f'Scatter Eff {procesos} procesos', linewidth=2)
            ax2.plot(data['Tamanio'], data['EficienciaBroadcast'], 's--',
                     label=f'Broadcast Eff {procesos} procesos', linewidth=2, alpha=0.7)

        ax2.axhline(y=100, color='r', linestyle='--', alpha=0.5, label='Eficiencia Ideal')
        ax2.set_xlabel('Tamaño de Matriz')
        ax2.set_ylabel('Eficiencia (%)')
        ax2.set_title('Escalabilidad Débil - Eficiencia')
        ax2.legend()
        ax2.grid(True, alpha=0.3)

        plt.tight_layout()
        plt.savefig(self.output_dir / 'weak_scaling.png', dpi=300, bbox_inches='tight')
        plt.close()

    def plot_comparison_heatmap(self, df, metric='SpeedupScatter'):
        """Mapa de calor para comparación de configuraciones"""
        # Crear matriz para el heatmap
        pivot_data = df.pivot_table(values=metric,
                                    index='Tamanio',
                                    columns='Procesos',
                                    aggfunc='mean')

        plt.figure(figsize=(10, 8))
        sns.heatmap(pivot_data, annot=True, fmt='.2f', cmap='YlOrRd',
                    cbar_kws={'label': metric})
        plt.title(f'Mapa de Calor - {metric}\nConfiguraciones Óptimas')
        plt.xlabel('Número de Procesos')
        plt.ylabel('Tamaño de Matriz')

        plt.tight_layout()
        plt.savefig(self.output_dir / f'heatmap_{metric}.png', dpi=300, bbox_inches='tight')
        plt.close()

    def plot_strategy_comparison(self, df):
        """Comparación detallada entre estrategias MPI"""
        fig, axes = plt.subplots(2, 2, figsize=(15, 12))
        axes = axes.flatten()

        metrics = [
            ('SpeedupScatter', 'SpeedupBroadcast', 'Comparación de Speedup'),
            ('EficienciaScatter', 'EficienciaBroadcast', 'Comparación de Eficiencia (%)'),
            ('TiempoScatter', 'TiempoBroadcast', 'Comparación de Tiempos (s)'),
        ]

        for idx, (metric1, metric2, title) in enumerate(metrics):
            if idx >= len(axes) - 1:
                break

            ax = axes[idx]
            for tamanio in df['Tamanio'].unique():
                data = df[df['Tamanio'] == tamanio]
                ax.plot(data['Procesos'], data[metric1], 'o-',
                        label=f'Scatter {tamanio}x{tamanio}', alpha=0.8)
                ax.plot(data['Procesos'], data[metric2], 's--',
                        label=f'Broadcast {tamanio}x{tamanio}', alpha=0.8)

            ax.set_xlabel('Número de Procesos')
            ax.set_ylabel(title.split('(')[-1].split(')')[0] if '(' in title else 'Valor')
            ax.set_title(title)
            ax.legend(bbox_to_anchor=(1.05, 1), loc='upper left')
            ax.grid(True, alpha=0.3)

        # Cuarta gráfica: recomendaciones
        ax = axes[3]
        best_configs = []

        for tamanio in df['Tamanio'].unique():
            data = df[df['Tamanio'] == tamanio]
            if not data.empty:
                best_scatter = data.loc[data['SpeedupScatter'].idxmax()]
                best_broadcast = data.loc[data['SpeedupBroadcast'].idxmax()]

                best_configs.append({
                    'Tamanio': tamanio,
                    'Mejor Scatter': f"{best_scatter['Procesos']} procs",
                    'Speedup S': f"{best_scatter['SpeedupScatter']:.2f}x",
                    'Mejor Broadcast': f"{best_broadcast['Procesos']} procs",
                    'Speedup B': f"{best_broadcast['SpeedupBroadcast']:.2f}x"
                })

        if best_configs:
            config_df = pd.DataFrame(best_configs)
            ax.axis('off')
            table = ax.table(cellText=config_df.values,
                             colLabels=config_df.columns,
                             cellLoc='center',
                             loc='center')
            table.auto_set_font_size(False)
            table.set_fontsize(10)
            table.scale(1, 1.5)
            ax.set_title('Configuraciones Óptimas por Tamaño')

        plt.tight_layout()
        plt.savefig(self.output_dir / 'strategy_comparison.png', dpi=300, bbox_inches='tight')
        plt.close()

    def generate_report(self, df):
        """Generar reporte completo de gráficas"""
        print("Generando reporte de rendimiento...")

        # Gráficas de escalabilidad fuerte para cada tamaño
        for tamanio in df['Tamanio'].unique():
            self.plot_strong_scaling(df, tamanio)
            print(f"  - Escalabilidad fuerte {tamanio}x{tamanio}: ✓")

        # Gráficas de escalabilidad débil
        self.plot_weak_scaling(df)
        print("  - Escalabilidad débil: ✓")

        # Mapas de calor
        self.plot_comparison_heatmap(df, 'SpeedupScatter')
        self.plot_comparison_heatmap(df, 'EficienciaScatter')
        print("  - Mapas de calor: ✓")

        # Comparación de estrategias
        self.plot_strategy_comparison(df)
        print("  - Comparación de estrategias: ✓")

        # Gráfica adicional: tendencias generales
        self.plot_overall_trends(df)
        print("  - Tendencias generales: ✓")

        print(f"Reporte generado en: {self.output_dir}")

    def plot_overall_trends(self, df):
        """Tendencias generales de rendimiento"""
        fig, axes = plt.subplots(2, 2, figsize=(15, 12))

        # Speedup máximo por tamaño
        max_speedup = df.groupby('Tamanio').agg({
            'SpeedupScatter': 'max',
            'SpeedupBroadcast': 'max'
        }).reset_index()

        axes[0,0].plot(max_speedup['Tamanio'], max_speedup['SpeedupScatter'], 'o-',
                       label='Scatter', linewidth=2)
        axes[0,0].plot(max_speedup['Tamanio'], max_speedup['SpeedupBroadcast'], 's-',
                       label='Broadcast', linewidth=2)
        axes[0,0].set_xlabel('Tamaño de Matriz')
        axes[0,0].set_ylabel('Speedup Máximo')
        axes[0,0].set_title('Speedup Máximo por Tamaño de Matriz')
        axes[0,0].legend()
        axes[0,0].grid(True, alpha=0.3)

        # Eficiencia máxima por tamaño
        max_eff = df.groupby('Tamanio').agg({
            'EficienciaScatter': 'max',
            'EficienciaBroadcast': 'max'
        }).reset_index()

        axes[0,1].plot(max_eff['Tamanio'], max_eff['EficienciaScatter'], 'o-',
                       label='Scatter', linewidth=2)
        axes[0,1].plot(max_eff['Tamanio'], max_eff['EficienciaBroadcast'], 's-',
                       label='Broadcast', linewidth=2)
        axes[0,1].axhline(y=100, color='r', linestyle='--', alpha=0.5, label='Ideal')
        axes[0,1].set_xlabel('Tamaño de Matriz')
        axes[0,1].set_ylabel('Eficiencia Máxima (%)')
        axes[0,1].set_title('Eficiencia Máxima por Tamaño de Matriz')
        axes[0,1].legend()
        axes[0,1].grid(True, alpha=0.3)

        # Tiempo mínimo por tamaño
        min_time = df.groupby('Tamanio').agg({
            'TiempoScatter': 'min',
            'TiempoBroadcast': 'min'
        }).reset_index()

        axes[1,0].plot(min_time['Tamanio'], min_time['TiempoScatter'], 'o-',
                       label='Scatter', linewidth=2)
        axes[1,0].plot(min_time['Tamanio'], min_time['TiempoBroadcast'], 's-',
                       label='Broadcast', linewidth=2)
        axes[1,0].set_xlabel('Tamaño de Matriz')
        axes[1,0].set_ylabel('Tiempo Mínimo (s)')
        axes[1,0].set_title('Tiempo Mínimo por Tamaño de Matriz')
        axes[1,0].legend()
        axes[1,0].grid(True, alpha=0.3)

        # Procesos óptimos por tamaño
        optimal_procs = []
        for tamanio in df['Tamanio'].unique():
            data = df[df['Tamanio'] == tamanio]
            if not data.empty:
                best_scatter = data.loc[data['SpeedupScatter'].idxmax()]
                optimal_procs.append({
                    'Tamanio': tamanio,
                    'Procesos': best_scatter['Procesos'],
                    'Speedup': best_scatter['SpeedupScatter'],
                    'Estrategia': 'Scatter'
                })

        optimal_df = pd.DataFrame(optimal_procs)
        if not optimal_df.empty:
            axes[1,1].bar(optimal_df['Tamanio'].astype(str), optimal_df['Procesos'],
                          alpha=0.7, color='skyblue')
            axes[1,1].set_xlabel('Tamaño de Matriz')
            axes[1,1].set_ylabel('Procesos Óptimos')
            axes[1,1].set_title('Procesos Óptimos por Tamaño de Matriz')
            axes[1,1].grid(True, alpha=0.3)

            # Anotar speedup en las barras
            for idx, row in optimal_df.iterrows():
                axes[1,1].text(idx, row['Procesos'] + 0.1, f"{row['Speedup']:.1f}x",
                               ha='center', va='bottom')

        plt.tight_layout()
        plt.savefig(self.output_dir / 'overall_trends.png', dpi=300, bbox_inches='tight')
        plt.close()

def main():
    if len(sys.argv) < 2:
        print("Uso: python plot_results.py <archivo_csv> [directorio_salida]")
        sys.exit(1)

    csv_file = sys.argv[1]
    output_dir = sys.argv[2] if len(sys.argv) > 2 else "performance_charts"

    if not os.path.exists(csv_file):
        print(f"Error: Archivo no encontrado: {csv_file}")
        sys.exit(1)

    try:
        # Leer datos
        df = pd.read_csv(csv_file)
        print(f"Datos cargados: {len(df)} registros")
        print(f"Columnas: {list(df.columns)}")

        # Crear plotter y generar reporte
        plotter = PerformancePlotter(output_dir)
        plotter.generate_report(df)

        print(f"Gráficas generadas en: {output_dir}")

    except Exception as e:
        print(f"Error procesando datos: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()