#!/bin/bash
# ============================================================
# Script de experimentos: Motor Kalah con OpenMP
# Ejecutar desde la raíz del proyecto (directorio motor/)
# Requiere: mancala_bench compilado en build/
# ============================================================

set -euo pipefail

BENCH="./build/mancala_bench"
SUITE="./tests/suite_midgame.txt"
OUT="./resultados_midgame"

mkdir -p "$OUT"

DEPTHS=(4 6 8 10 12)
THREADS=(1 2 4 8)

echo "=============================="
echo " Suite: $SUITE"
echo " Profundidades: ${DEPTHS[*]}"
echo " Hilos: ${THREADS[*]}"
echo "=============================="

for depth in "${DEPTHS[@]}"; do
    for threads in "${THREADS[@]}"; do
        CSV="${OUT}/midgame_d${depth}_t${threads}.csv"
        echo -n "  depth=$depth threads=$threads ... "
        $BENCH \
            --depth "$depth" \
            --positions "$SUITE" \
            --threads "$threads" \
            --csv "$CSV" \
            > /dev/null 2>&1
        echo "OK → $CSV"
    done
done

echo ""
echo "Experimentos completados. Resultados en: $OUT"
