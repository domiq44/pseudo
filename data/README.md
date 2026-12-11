# Exemples d'algorithmes

Trente-deux exemples numérotés, du programme le plus court (`01`, 8 lignes) au
programme complet (`32`, cas limites exhaustifs). Ce fichier est la
seule source de vérité pour le catalogue des exemples : notions couvertes,
entrées stdin requises en mode batch et résultats attendus. Les sémantiques
(codes de sortie, mode `--strict`) sont décrites dans le
[guide utilisateur](../docs/USER_GUIDE.md).

## Exécution

```bash
# Interactif (interface ncurses, pas à pas avec espace)
./build/algo data/01_addition_deux_nombres.txt

# Batch sans entrée (stdout = sorties Afficher, code 0 si aucune erreur)
./build/algo --batch data/05_somme_pas_positif_et_negatif.txt

# Batch avec saisie stdin (exemples 09, 10, 11, 14, 16, 19, 20, 22, 25, 26, 27, 28, 29, voir tableau)
printf '50\n30\n42\n' | ./build/algo --batch data/10_jeu_nombre_mystere_avec_lire.txt
```

## Catalogue

| Fichier | Notions | Entrée stdin (batch) | Résultat attendu |
| ------- | ------- | -------------------- | ---------------- |
| `01_addition_deux_nombres.txt` | Variables, addition, `Afficher` | — | `Somme: 42` |
| `02_perimetre_et_aire_rectangle_reel.txt` | Réels, parenthèses, priorités | — | `Perimetre: 33.4`, `Aire: 52.5` |
| `03_comparaison_egalite_et_booleens.txt` | `Si` avec `=`, `Sinon` imbriqué, `et/ou/non` | — | `Majeur: Faux`, `Moins de 18 ans`, `Verification: Vrai` |
| `04_table_multiplication_paires_pour.txt` | `Pour`, modulo `%`, `Si` en boucle | — | 5 lignes : `7 x 2 = 14` … `7 x 10 = 70` |
| `05_somme_pas_positif_et_negatif.txt` | `Pour … pas 3`, `pas -1` | — | `Somme: 1717`, 34 termes, décompte de 5 à 1 |
| `06_factorielle_avec_tantque.txt` | `TantQue/Faire` | — | `Factorielle de 10 : 3628800` |
| `07_fibonacci_avec_repeter.txt` | `Repeter/Jusqu'a` | — | `0, 1, 1, 2, 3, 5, 8, 13, 21, 34` |
| `08_chaines_concat_comparaison.txt` | Chaînes, concaténation, `<>` sur chaînes, virgule en chaîne | — | `Bonjour Alice Dupont !`, `liste, complete` |
| `09_programme_entierement_en_anglais.txt` | Mots-clés anglais, `Read`, `and/or/not`, `True` | `7` puis `Alice` | `Success: Alice 10 6 9`, `Not works`, `Vrai` |
| `10_jeu_nombre_mystere_avec_lire.txt` | `Lire`, recherche en boucle, `Si/Sinon` | `50`, `30`, `42` | `Trop grand`, `Trop petit`, `trouve en 3 essais` |
| `11_moyenne_notes_reel_accentue.txt` | Type accentué `réel`, `Lire` en boucle, division | `4`, `10`, `12.5`, `14`, `15.5` | `Somme: 52`, `Moyenne: 13` |
| `12_nombres_premiers_boucles_imbriquees.txt` | `Pour` imbriquées, `%` | — | `2, 3, 5, 7, 11, 13, 17, 19, 23, 29` |
| `13_pyramide_etoiles_chaine_variable.txt` | Chaîne construite en boucle, boucles imbriquées | — | Pyramide de 5 lignes d'étoiles |
| `14_caisse_enregistreuse_avec_lire.txt` | `Lire` sentinelle, remise, TVA, monnaie | `10`, `2`, `5`, `3`, `0`, `50` | `Sous-total: 35`, `Total TTC: 42`, `Monnaie a rendre: 8` |
| `15_calcul_impot_tranches_si_imbriques.txt` | `Si/Sinon` sur 4 niveaux | — | `Tranche: 30%`, `Impot: 9600`, `Revenu net: 22400` |
| `16_epargne_interets_composes_complet.txt` | Programme complet : E/S, boucles imbriquées, conditions, réels, `Repeter` | `1000`, `100`, `5`, `2`, `3000` | `Objectif atteint`, 1 retrait, `Solde apres retraits: 2623.53` |
| `17_si_imbriques_multi_niveaux.txt` | `Si`/`Sinon`/`FinSi` 4 niveaux, `et`/`ou`/`non` combinés | — | `Exonere etudiant` |
| `18_pour_dans_pour_dans_tantque.txt` | `Pour` imbriquées (3 niveaux) + `TantQue` externe | — | `Total : 108` |
| `19_repeter_jusqua_sentinelle.txt` | `Repeter`/`Jusqu'a` sentinelle (`0`) | `5`, `3`, `7`, `0` | `Somme totale : 15` |
| `20_validation_entree_boucle.txt` | `Lire` dans `Repeter` + `Si` validation menu 1-3 | `4`, `2` | `Option B selectionnee` |
| `21_afficher_multiples_virgules.txt` | `Afficher` 5 arguments, types mélangés, virgule dans chaîne | — | `Entier : 42 \| Reel : 3.14 \| Chaine : hello, world \| Booleen : Vrai \| Autre : 100` |
| `22_concat_chaines_boucle.txt` | Construction chaîne par concaténation dans `Pour` | `un`, `deux`, `trois`, `quatre`, `cinq` | `Phrase complete : un deux trois quatre cinq` |
| `23_tri_bulles_simule.txt` | Tri à bulles simulé (variables v1..v5), drapeau echange | — | `Avant tri : 5 2 8 1 9`, `Apres tri : 1 2 5 8 9` |
| `24_recherche_sequentielle.txt` | Recherche linéaire `TantQue` + drapeau `trouve` | — | `Trouve a la position 5` |
| `25_pgcd_euclide.txt` | `TantQue` + modulo pour PGCD (Euclide) | `48`, `18` | `PGCD : 6` |
| `26_conversion_base.txt` | Conversion décimal→base (2/8/16) `Repeter` + concat + division | `255`, `16` | `Resultat : FF` |
| `27_suite_syracuse.txt` | Suite Collatz `TantQue` + `Si` pair/impair | `7` | `Suite : 7 22 11 34 17 52 26 13 40 20 10 5 16 8 4 2 1`, `Etapes : 16` |
| `28_menu_interactif.txt` | Menu `Repeter` + `Lire` choix + `Si` multiples + `Jusqu'a` quitter | `1`, `10`, `5`, `5` | `Resultat : 15`, `Au revoir !` |
| `29_compteur_occurrences.txt` | Comptage chiffre dans nombre (modulo 10, division) | `1234321`, `3` | `Occurrences : 2` |
| `30_horloge_secondes.txt` | `Pour` imbriquées h/m/s (0-2, 0-1, 0-5) formatage | — | 36 lignes `00:00:00` à `02:01:05` |
| `31_operateurs_comparaison_chaines.txt` | `<`, `>`, `<=`, `>=`, `<>` chaînes (ordre lexicographique) | — | `Faux`, `Vrai`, `Vrai`, `Faux`, `Vrai`, `Vrai` (etc.) |
| `32_cas_limites_boucles_vides.txt` | Bornes vides, 1 itération, step 2, `TantQue` faux, `Repeter` 1 it. | — | `Iterations : 0`, `0`, `1`, `0`, `1`, `5` |

Tous les exemples s'exécutent sans erreur en mode batch (code de sortie `0`)
avec les entrées ci-dessus, y compris en mode `--strict` (aucune variable
non déclarée). Le mode batch et ses codes de sortie sont couverts par
`tests/integration.sh` (`make test-integration`).
