#!/bin/sh
# Roda o programa em cada entradaN.txt e compara com saidaN_esperada.txt.
# Uso: make -f Makefile_rotabr test   (ou: sh run_testes.sh, com ./rotabr compilado)
falhas=0
for entrada in entrada*.txt; do
    n=${entrada#entrada}; n=${n%.txt}
    esperada="saida${n}_esperada.txt"
    if ./rotabr < "$entrada" | diff -q - "$esperada" > /dev/null; then
        echo "[ok]    $entrada"
    else
        echo "[FALHA] $entrada (diferenca em relacao a $esperada)"
        falhas=$((falhas + 1))
    fi
done
[ "$falhas" -eq 0 ] && echo "Todos os testes passaram." || echo "Houve falhas."
exit $falhas
