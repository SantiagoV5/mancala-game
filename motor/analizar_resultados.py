#!/usr/bin/env python3
"""
analizar_resultados.py
Analiza los CSVs del benchmark de Kalah y produce tablas de:
  - Reducción de nodos (Minimax vs Alfa-Beta)
  - Speedup y eficiencia (Alfa-Beta paralelo)

Uso:
  python3 analizar_resultados.py [--dir CARPETA_CSV] [--out informe.md]
"""

import os
import sys
import glob
import argparse
import pandas as pd
import numpy as np

# ── Helpers ────────────────────────────────────────────────────────────────────

def load_csvs(directory):
    """Carga todos los CSV del directorio y devuelve un DataFrame consolidado."""
    pattern = os.path.join(directory, "*.csv")
    files = sorted(glob.glob(pattern))
    if not files:
        raise FileNotFoundError(f"No se encontraron CSV en: {directory}")
    frames = []
    for f in files:
        df = pd.read_csv(f)
        frames.append(df)
    return pd.concat(frames, ignore_index=True)

def fmt(n, suffix=""):
    """Formatea un número con separadores de miles."""
    if isinstance(n, float):
        if np.isinf(n) or np.isnan(n):
            return "—"
        return f"{n:,.2f}{suffix}"
    return f"{n:,}{suffix}"

def reduction_pct(mm, ab):
    if mm == 0:
        return "—"
    return f"{(1 - ab/mm)*100:.1f}%"

# ── Sección 1: Reducción de nodos ─────────────────────────────────────────────

def tabla_reduccion_nodos(df):
    """
    Tabla: para cada posición no-trivial × depth, muestra
    nodos Minimax, nodos Alfa-Beta, reducción (%) y podas.
    Usa solo datos de 1 hilo para no mezclar con paralelismo.
    """
    d1 = df[df["threads"] == 1].copy()
    # Filtrar posiciones triviales (minimax_nodes <= 10)
    d1 = d1[d1["minimax_nodes"] > 10]

    rows = []
    for (depth, pos, player), g in d1.groupby(["depth","position","player"]):
        row = g.iloc[0]
        rows.append({
            "Pos.": int(pos),
            "Jugador": player,
            "depth": int(depth),
            "Nodos MM": int(row["minimax_nodes"]),
            "Nodos AB": int(row["alphabeta_nodes"]),
            "Reducción": reduction_pct(row["minimax_nodes"], row["alphabeta_nodes"]),
            "Podas": int(row["prunes"]),
            "T_MM (ms)": int(row["minimax_ms"]),
            "T_AB (ms)": int(row["alphabeta_ms"]),
        })

    return pd.DataFrame(rows).sort_values(["depth","Pos."])

# ── Sección 2: Speedup y eficiencia ───────────────────────────────────────────

def tabla_speedup(df):
    """
    Tabla de speedup y eficiencia del Alfa-Beta paralelo.
    Agrupa por depth, toma los tiempos de alphabeta_ms
    y calcula speedup respecto a 1 hilo.
    Promedia sobre todas las posiciones con tiempo > 0.
    """
    ab = df[["depth","threads","position","alphabeta_ms","alphabeta_nodes","prunes"]].copy()
    # Solo posiciones con tiempo medible
    ab = ab[ab["alphabeta_ms"] > 0]
    if ab.empty:
        # Fallback: incluir posiciones con nodes > 1000
        ab = df[df["alphabeta_nodes"] > 1000][
            ["depth","threads","position","alphabeta_ms","alphabeta_nodes","prunes"]
        ].copy()

    rows = []
    for depth, gd in ab.groupby("depth"):
        # Tiempo de referencia (1 hilo) — promedio sobre posiciones
        t1_by_pos = gd[gd["threads"]==1].set_index("position")["alphabeta_ms"]
        if t1_by_pos.empty:
            continue
        t1_mean = t1_by_pos.mean()

        for threads, gt in gd.groupby("threads"):
            t_mean = gt["alphabeta_ms"].mean()
            speedup = t1_mean / t_mean if t_mean > 0 else np.nan
            efficiency = speedup / threads if not np.isnan(speedup) else np.nan
            nodes_mean = gt["alphabeta_nodes"].mean()
            prunes_mean = gt["prunes"].mean()
            rows.append({
                "depth": int(depth),
                "hilos": int(threads),
                "T_1hilo (ms)": round(t1_mean, 1),
                "T_Nhilos (ms)": round(t_mean, 1),
                "Speedup": round(speedup, 2) if not np.isnan(speedup) else "—",
                "Eficiencia": round(efficiency, 2) if not np.isnan(efficiency) else "—",
                "Nodos AB (avg)": int(nodes_mean),
                "Podas (avg)": int(prunes_mean),
            })

    return pd.DataFrame(rows).sort_values(["depth","hilos"])

# ── Markdown helper ────────────────────────────────────────────────────────────

def df_to_markdown(df):
    cols = list(df.columns)
    header = "| " + " | ".join(cols) + " |"
    sep    = "| " + " | ".join(["---"]*len(cols)) + " |"
    lines  = [header, sep]
    for _, row in df.iterrows():
        cells = []
        for c in cols:
            v = row[c]
            if isinstance(v, float):
                cells.append(f"{v:,.2f}" if not np.isnan(v) else "—")
            elif isinstance(v, (int, np.integer)):
                cells.append(f"{v:,}")
            else:
                cells.append(str(v))
        lines.append("| " + " | ".join(cells) + " |")
    return "\n".join(lines)

# ── Main ───────────────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--dir", default=".", help="Directorio con CSV")
    parser.add_argument("--out", default=None, help="Archivo Markdown de salida")
    args = parser.parse_args()

    df = load_csvs(args.dir)
    print(f"Registros cargados: {len(df)}")
    print(f"Profundidades disponibles: {sorted(df['depth'].unique())}")
    print(f"Hilos disponibles: {sorted(df['threads'].unique())}")
    print(f"Posiciones disponibles: {sorted(df['position'].unique())}")
    print()

    t_reduccion = tabla_reduccion_nodos(df)
    t_speedup   = tabla_speedup(df)

    print("=== TABLA 1: REDUCCIÓN DE NODOS (Minimax vs Alfa-Beta, 1 hilo) ===")
    print(t_reduccion.to_string(index=False))
    print()
    print("=== TABLA 2: SPEEDUP Y EFICIENCIA (Alfa-Beta paralelo) ===")
    print(t_speedup.to_string(index=False))

    if args.out:
        with open(args.out, "w") as f:
            f.write("## Resultados experimentales del motor Kalah\n\n")
            f.write("### Tabla 1: Reducción de nodos (Minimax vs Alfa-Beta, 1 hilo)\n\n")
            f.write(df_to_markdown(t_reduccion))
            f.write("\n\n### Tabla 2: Speedup y eficiencia (Alfa-Beta paralelo)\n\n")
            f.write(df_to_markdown(t_speedup))
            f.write("\n")
        print(f"\nGuardado en: {args.out}")

if __name__ == "__main__":
    main()
