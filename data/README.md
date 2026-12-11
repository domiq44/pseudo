# Exemples d'algorithmes

Seize exemples numérotés, du programme le plus court (`01`, 8 lignes) au
programme complet (`16`, combinant toutes les structures). Ce fichier est la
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

# Batch avec saisie stdin (exemples 09, 10, 11, 14, 16, voir tableau)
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

Tous les exemples s'exécutent sans erreur en mode batch (code de sortie `0`)
avec les entrées ci-dessus, y compris en mode `--strict` (aucune variable
non déclarée). Le mode batch et ses codes de sortie sont couverts par
`tests/integration.sh` (`make test-integration`).
