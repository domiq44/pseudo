#!/bin/sh
# Tests d'intégration du mode batch : vérifient stdout ET code de sortie
# du binaire ./build/algo (la suite unitaire C ne couvre pas main.c).
# Usage : sh tests/integration.sh [chemin_vers_algo]

set -u

BIN=${1:-./build/algo}
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

passed=0
failed=0

# check_result <description> <statut attendu> <sortie attendue> <statut réel> <sortie réelle>
check_result() {
  if [ "$2" = "$4" ] && [ "$3" = "$5" ]; then
    passed=$((passed + 1))
    printf 'ok - %s\n' "$1"
  else
    failed=$((failed + 1))
    printf 'FAIL - %s\n  attendu: statut=%s sortie=%s\n  obtenu:  statut=%s sortie=%s\n' \
      "$1" "$2" "$3" "$4" "$5" >&2
  fi
}

# Programme valide avec égalité en condition (régression P0) : statut 0.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 1\nSi x = 1 Alors\n  Afficher "oui"\nSinon\n  Afficher "non"\nFinSi\nFin\n' \
  > "$TMP_DIR/valid.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/valid.txt" 2>/dev/null)
status=$?
check_result "batch valide, égalité en condition" 0 "oui" "$status" "$output"

# Erreur stricte (variable non déclarée lue) : statut 1.
printf 'Algorithm T\nDebut\nAfficher y\nFin\n' > "$TMP_DIR/strict.txt"
output=$(timeout 5 "$BIN" --batch --strict "$TMP_DIR/strict.txt" 2>/dev/null)
status=$?
check_result "batch --strict, variable non déclarée" 1 "0" "$status" "$output"

# Division par zéro : statut 1.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 5 / 0\nAfficher x\nFin\n' \
  > "$TMP_DIR/div0.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/div0.txt" 2>/dev/null)
status=$?
check_result "batch, division par zéro" 1 "0" "$status" "$output"

# Bloc orphelin détecté au parsing : statut 1, exécution terminée.
printf 'Algorithm T\nDebut\nAfficher "hi"\nFinTantQue\nAfficher "end"\nFin\n' \
  > "$TMP_DIR/orphan.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/orphan.txt" 2>/dev/null)
status=$?
check_result "batch, FinTantQue orphelin" 1 "$(printf 'hi\nend')" "$status" "$output"

# Saisie stdin en batch : statut 0 et valeur lue.
printf 'Algorithm T\nVariable x : integer\nDebut\nLire x\nAfficher x\nFin\n' \
  > "$TMP_DIR/input.txt"
output=$(printf '42\n' | timeout 5 "$BIN" --batch "$TMP_DIR/input.txt" 2>/dev/null)
status=$?
check_result "batch, Lire depuis stdin" 0 "42" "$status" "$output"

# Boucle infinie bornée par --max-steps : statut 1, terminaison rapide.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 0\nTantQue Vrai Faire\n  x <- x + 1\nFinTantQue\nFin\n' \
  > "$TMP_DIR/infinite.txt"
output=$(timeout 5 "$BIN" --batch --max-steps 1000 "$TMP_DIR/infinite.txt" 2>/dev/null)
status=$?
check_result "batch, boucle infinie bornée par --max-steps" 1 "" "$status" "$output"

# Lire sur EOF (stdin vide) : erreur comptée, exécution arrêtée, statut 1.
printf 'Algorithm T\nVariable x : integer\nDebut\nLire x\nAfficher x\nFin\n' \
  > "$TMP_DIR/eof.txt"
output=$(printf '' | timeout 5 "$BIN" --batch "$TMP_DIR/eof.txt" 2>/dev/null)
status=$?
check_result "batch, Lire sur EOF" 1 "" "$status" "$output"

# Assignation typée incompatible : erreur comptée, variable inchangée.
printf 'Algorithm T\nVariable x : integer\nDebut\nx <- 5\nx <- "abc"\nAfficher x\nFin\n' \
  > "$TMP_DIR/type_mismatch.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/type_mismatch.txt" 2>/dev/null)
status=$?
check_result "batch, assignation incompatible rejetée" 1 "5" "$status" "$output"

# Débordement entier : saturation + erreur comptée.
printf 'Algorithm T\nDebut\nAfficher 2147483647 + 1\nFin\n' \
  > "$TMP_DIR/overflow.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/overflow.txt" 2>/dev/null)
status=$?
check_result "batch, débordement entier saturé" 1 "2147483647" "$status" "$output"

# Court-circuit : les divisions par zéro des branches mortes ne comptent
# aucune erreur (statut 0).
printf 'Algorithm T\nDebut\nAfficher Faux et (1/0=0)\nAfficher Vrai ou (1/0=0)\nFin\n' \
  > "$TMP_DIR/short_circuit.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/short_circuit.txt" 2>/dev/null)
status=$?
check_result "batch, court-circuit et/ou" 0 "$(printf 'Faux\nVrai')" "$status" "$output"

# Pas nul : erreur comptée au parsing, pas de 1 appliqué, statut 1.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 3 pas 0\n  Afficher i\nFinPour\nFin\n' \
  > "$TMP_DIR/pas_zero.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/pas_zero.txt" 2>/dev/null)
status=$?
check_result "batch, pas 0 rejeté" 1 "$(printf '1\n2\n3')" "$status" "$output"

# Fin final manquant : erreur comptée au parsing, la boucle Pour se termine
# normalement (pas de répétition jusqu'au budget d'étapes), statut 1.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 3\n  Afficher i\nFinPour\n' \
  > "$TMP_DIR/missing_fin.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/missing_fin.txt" 2>/dev/null)
status=$?
check_result "batch, Fin final manquant rejeté" 1 "$(printf '1\n2\n3')" "$status" "$output"

# Troncature du tampon de résultats : 500 lignes de 11 octets > 4096.
printf 'Algorithm T\nVariable i : integer\nDebut\nPour i de 1 a 500\n  Afficher "0123456789"\nFinPour\nFin\n' \
  > "$TMP_DIR/truncation.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/truncation.txt" 2>/dev/null)
status=$?
output_len=$(printf '%s' "$output" | wc -c)
if [ "$status" = 1 ] && [ "$output_len" -gt 4000 ] && [ "$output_len" -le 4096 ]; then
  passed=$((passed + 1))
  printf 'ok - batch, troncature du tampon de résultats\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, troncature du tampon de résultats\n  attendu: statut=1 taille<=4096\n  obtenu:  statut=%s taille=%s\n' "$status" "$output_len" >&2
fi

# Gros programme : 600 instructions Afficher séquentielles.
{
  printf 'Algorithm T\nDebut\n'
  i=1
  while [ "$i" -le 600 ]; do
    printf 'Afficher %s\n' "$i"
    i=$((i + 1))
  done
  printf 'Fin\n'
} > "$TMP_DIR/big.txt"
output=$(timeout 5 "$BIN" --batch "$TMP_DIR/big.txt" 2>/dev/null)
status=$?
line_count=$(printf '%s\n' "$output" | wc -l)
first_line=$(printf '%s\n' "$output" | head -n 1)
last_line=$(printf '%s\n' "$output" | tail -n 1)
if [ "$status" = 0 ] && [ "$line_count" = 600 ] && [ "$first_line" = 1 ] && [ "$last_line" = 600 ]; then
  passed=$((passed + 1))
  printf 'ok - batch, gros programme (600 instructions)\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, gros programme (600 instructions)\n  obtenu: statut=%s lignes=%s première=%s dernière=%s\n' "$status" "$line_count" "$first_line" "$last_line" >&2
fi

# Fichier source trop grand (> 1 Mio) : rejet explicite, code 1.
head -c 1100000 /dev/zero | tr '\0' 'a' > "$TMP_DIR/too_big.txt"
timeout 5 "$BIN" --batch "$TMP_DIR/too_big.txt" > /dev/null 2> "$TMP_DIR/too_big.err"
status=$?
if [ "$status" = 1 ] && grep -q "file too large" "$TMP_DIR/too_big.err"; then
  passed=$((passed + 1))
  printf 'ok - batch, fichier source trop grand rejeté\n'
else
  failed=$((failed + 1))
  printf 'FAIL - batch, fichier source trop grand rejeté\n  attendu: statut=1 et message "file too large"\n  obtenu:  statut=%s\n' "$status" >&2
fi

printf '\nIntegration: %d passed, %d failed\n' "$passed" "$failed"
[ "$failed" -eq 0 ]
