# Guide développeur

Documentation technique pour les contributeurs du projet `algo_pseudo_code`.

---

## Table des matières

- [Architecture](#architecture)
- [Structure du projet](#structure-du-projet)
- [Compilation](#compilation)
- [Tests unitaires](#tests-unitaires)
- [Qualité du code](#qualité-du-code)
- [Intégration continue (CI)](#intégration-continue-ci)
- [Conventions](#conventions)

---

## Architecture

L'application suit une architecture modulaire avec séparation des responsabilités :

| Module | Fichier | Responsabilité |
| -------- | --------- | ---------------- |
| Types et contexte | `include/app.h` | Structures `App`, `Stmt`, `Var`, `Value`, énumérations |
| Évaluateur d'expressions | `src/expr.c` / `include/expr.h` | Parseur descendant récursif, priorités d'opérateurs |
| Analyseur syntaxique | `src/parser.c` / `include/parser.h` | Classification, normalisation EN→FR, matching de blocs |
| Machine virtuelle | `src/vm.c` / `include/vm.h` | Exécution pas à pas, gestion variables, E/S |
| Journalisation | `src/log.c` / `include/log.h` | Logs horodatés (INFO/WARN/ERROR/TRACE) |
| Utilitaires | `src/utils.c` / `include/utils.h` | `safe_strcpy`, `safe_strcat` |
| Configuration | `src/config.c` / `include/config.h` | Fichier INI utilisateur (couleurs UI + coloration syntaxique, raccourcis) |
| Interface ncurses | `src/ui.c` / `include/ui.h` | Dessin panneaux, coloration syntaxique, barre de statut, écran d'aide, sélection texte |
| Presse-papiers | `src/clipboard.c` / `include/clipboard.h` | Copie sélection vers presse-papiers système (xclip/pbcopy) |
| Redimensionnement | `src/resize.c` / `include/resize.h` | Gestion `SIGWINCH`, recalcul géométrie panneaux |
| Point d'entrée / CLI | `src/main.c` | Arguments, chargement fichier, orchestration, boucle événementielle |

Le contexte `App*` est passé explicitement aux fonctions du cœur
(`expr`/`parser`/`vm`). Exceptions assumées, limitées au processus : curseur
`parser_ptr` (`expr.c`), fichier de log global (`log.c`), tampons statiques
de normalisation (`parser.c`) et instance `App` statique de `main.c` (sa
taille, ~5 Mio, interdit la pile). Conséquence : un seul programme à la fois
par processus, pas de réentrance — les tests partagent donc une `App`
globale, réinitialisée entre cas.

### Contrats internes à connaître

- `error_count` est remis à zéro en tête de `parse_program`, incrémenté par
  la validation de blocs et par les erreurs d'exécution, et conservé par
  `reset_exec` : `run_batch` s'en sert pour le code de sortie du mode batch
  (sémantique utilisateur dans le guide utilisateur).
- `classify()` teste les mots-clés de structure **avant** la détection
  d'assignation, et ses scans de `<-`/`=` ignorent les chaînes littérales :
  `Si x = 1 Alors` n'est pas une assignation.
- L'appariement de blocs utilise une pile **typée et bornée** (1024) :
  fermetures orphelines, blocs croisés ou non fermés sont signalés et
  laissent les `jump` à `-1`, valeurs gardées côté VM (pas de saut hors
  tableau, exécution dégradée mais terminante).
- `/` et `%` par zéro sont gardés dans `expr.c` (log + résultat `0`).
- Les erreurs de type sont comptées dans `error_count` : arithmétique sur
  chaîne/booléen (`parse_add`/`parse_mul`), `%` non entier, comparaisons
  entre familles incompatibles, `et/ou/non` sur chaîne, condition chaîne
  (`value_truth` dans `vm.c`). Le résultat neutre (`0`/`Faux`) permet une
  exécution dégradée mais jamais silencieuse. Seul `+` avec une chaîne
  reste une concaténation (conversion texte de l'autre opérande).
- L'arithmétique entière passe par `checked_int` (`expr.c`) : calcul en
  64 bits, saturation à `INT_MAX`/`INT_MIN` + erreur comptée en cas de
  dépassement, jamais de wrap ni de débordement signé indéfini.
- L'assignation respecte le type déclaré (`assign_value` dans `vm.c`) :
  seules les conversions sans perte passent (entier → réel, réel intégral
  dans les bornes → entier) ; toute autre combinaison est une erreur
  comptée et la variable garde sa valeur. Une variable non déclarée en
  mode non strict adopte le type de la valeur assignée.
- La terminaison est bornée par un budget d'étapes : `steps` est remis à
  zéro par `reset_exec`, `max_steps` (0 = illimité) est fixé par
  `--max-steps` (défaut `DEFAULT_MAX_STEPS` dans `main.c`) ; dépassement
  = erreur comptée et arrêt. `Lire` en batch signale l'EOF (erreur
  comptée, exécution arrêtée pour ne pas boucler sur des EOF répétés) et
  les entrées invalides par `error_count` (valeur zéro du type déclaré,
  exécution poursuivie) ; la virgule
  décimale est acceptée pour les réels.
- `et`/`ou` sont en court-circuit (`skipping_expr` dans `expr.c`) : quand
  le membre gauche décide du résultat, le membre droit est toujours
  traversé syntaxiquement mais ses erreurs (division/modulo par zéro,
  erreurs de type, débordement, variable indéfinie en mode strict) ne
  sont pas comptées. La profondeur de récursion du parseur descendant
  (parenthèses, chaînes unaires) est bornée par `MAX_PARSE_DEPTH` :
  au-delà, erreur comptée au lieu d'un éventuel dépassement de pile.
- Le pas d'une boucle `Pour` est validé au parsing (`parser.c`) : pas
  nul, non numérique ou hors limites = erreur comptée, avec repli sur
  un pas de 1 (ou la borne saturée) pour garantir la terminaison.
- Aucune troncature silencieuse : fichier source >1 Mio rejeté par
  `load_file` (`main.c`, code 1), dépassement de `MAX_STMTS` diagnostiqué
  au parsing, dépassement de `MAX_VARS` diagnostiqué en déclaration
  (`vm.c`), et tampon de résultats saturé compté une seule fois
  (`results_truncated` dans `append_result`, réinitialisé par
  `reset_exec`).
- **Boucles `Pour` imbriquées dans `TantQue` / `Repeter`** : au redémarrage
  de la boucle extérieure (`ST_ENDWHILE`, `ST_UNTIL`), les drapeaux
  `FOR.initialized` des `Pour` internes sont remis à zéro afin que chaque
  itération réinitialise correctement l'indice de boucle (correction
  `vm.c` lignes ~528-540 et ~670-690).

### Coloration syntaxique (ncurses UI)

La fonction `draw_code()` dans `src/ui.c` implémente un lexeur complet
pour la coloration syntaxique style IDE. Elle utilise 13 paires de
couleurs ncurses (paires 5–13), toutes configurables via `config.ini`
(section `[colors]`):

| Paire | Option config | Défaut | Catégorie |
| ----- | ------------- | ------ | --------- |
| 5 | `kw_fg` / `kw_bg` | cyan / black | Mots-clés de contrôle (`Si`, `Alors`, `TantQue`, `Pour`, `Repeter`, `Variable`, `Afficher`, `Lire`, etc.) |
| 6 | `type_fg` / `type_bg` | magenta / black | Types (`entier`, `reel`, `chaine`, `booleen`, `integer`, `real`, `string`, `boolean`) |
| 7 | `str_fg` / `str_bg` | green / black | Chaînes littérales (`"texte"`) |
| 8 | `num_fg` / `num_bg` | yellow / black | Nombres (entiers, réels, notation scientifique) |
| 9 | `op_fg` / `op_bg` | red / black | Opérateurs (`<-`, `<>`, `<=`, `>=`, `+`, `-`, `*`, `/`, `%`, `=`, `<`, `>`) |
| 10 | `var_fg2` / `var_bg2` | white / black | Identificateurs de variables |
| 11 | `bool_fg` / `bool_bg` | cyan / black | Booléens (`Vrai`, `Faux`, `True`, `False`) |
| 12 | `builtin_fg` / `builtin_bg` | magenta / black | Opérateurs logiques en mots (`et`, `ou`, `non`, `and`, `or`, `not`, `mod`) |
| 13 | `comment_fg` / `comment_bg` | blue / black | Commentaires (`#`, `//`) |

Le lexeur reconnaît :

- Mots-clés par catégories (contrôle, types, booléens, builtins) — matching insensible à la casse
- Chaînes avec guillemets doubles (gère les guillemets échappés potentiels)
- Nombres entiers, décimaux, notation scientifique (`1e10`, `3.5E-2`)
- Opérateurs multi-caractères (`<-`, `<>`, `<=`, `>=`) détectés avant les mono-caractères
- Ponctuation (`()`, `:`, `;`, `,`)
- Commentaires à partir de `#` ou `//` jusqu'à la fin de ligne
- Identificateurs non reconnus comme mots-clés → coloration variable

La sélection de la couleur se fait via un tableau de correspondance
`token_colors[]` évitant les `switch` répétitifs (lint `bugprone-branch-clone`).
Les attributs `A_BOLD` s'appliquent aux mots-clés et booléens.

### Améliorations UI ncurses (décembre 2026)

L'interface a été enrichie de fonctionnalités type IDE :

#### Panneaux scrollables et focalisables

- Trois panneaux : Code (gauche), Variables (haut-droit), Résultats (bas-droit)
- Navigation : `Tab` / `Shift+Tab` pour cycler le focus
- Défilement par panneau : `Up`/`Down`, `PgUp`/`PgDn`, `Home`/`End`
- Indicateurs visuels : titre du panneau focalisé en **gras** avec flèches `^v`,
  ligne sélectionnée en vidéo inverse

#### Sélection de texte et copie

- `Shift+Up` / `Shift+Down` : étendre la sélection (lignes)
- `Escape` : effacer la sélection
- `Ctrl+C` : copier les lignes sélectionnées vers le presse-papiers système
  (`xclip -selection clipboard` sur Linux, `pbcopy` sur macOS)
- La sélection est effacée automatiquement au changement de focus ou au replay

#### Barre de statut minimaliste

Format : `[Focus] speed=Xms pc=Y/Z [STRICT] [h]help`

- Focus : Code / Variables / Resultats
- Vitesse d'exécution courante
- Compteur d'instructions (PC / total)
- Indicateur mode strict si actif
- Troncature par ellipsis si largeur insuffisante

#### Écran d'aide modal

- `h` ou `?` : affiche une superposition avec raccourcis classés
  (Navigation, Exécution, Sélection/Copie, Panneaux, Divers)
- Attend une touche pour fermer (toute touche = retour)

#### Enum `FocusPanel`

Ajoutée dans `include/ui.h` pour éviter les avertissements `clang-tidy`
`bugprone-easily-swappable-parameters` sur les paramètres `int` adjacents
des fonctions de dessin.

### Refactorisation SRP (décembre 2026)

`main.c` a été découpé pour respecter le principe de responsabilité unique :

| Ancien | Nouveau | Responsabilité |
| ------ | ------- | ---------------- |
| `main.c` (~1233 lignes) | `main.c` (~300 lignes) | CLI, chargement fichier, orchestration, boucle événementielle |
| — | `src/ui.c` + `include/ui.h` | Tout le dessin ncurses (panneaux, code, variables, résultats, statut, aide) |
| — | `src/clipboard.c` + `include/clipboard.h` | Copie presse-papiers (xclip/pbcopy) |
| — | `src/resize.c` + `include/resize.h` | Gestion `SIGWINCH`, recalcul géométrie |

Les en-têtes publics déclarent :

- `include/ui.h` : 5 fonctions de dessin (`ui_init`, `ui_draw_code`, `ui_draw_vars`, `ui_draw_results`, `ui_draw_status`, `ui_draw_help`, `ui_cleanup`)
- `include/clipboard.h` : `clipboard_copy(const char*)`, `clipboard_available()`
- `include/resize.h` : `resize_handle(App*)`

## Structure du projet

```text
├── include/              # En-têtes publics
│   ├── app.h             # Types et structures (prototypes dans les en-têtes de module)
│   ├── expr.h            # eval_expr()
│   ├── parser.h          # parse_program(), classify()
│   ├── vm.h              # find_var(), add_var(), reset_exec(), step_one()
│   ├── log.h             # log_init(), log_info(), log_warn(), log_error(), log_trace()
│   ├── utils.h           # safe_strcpy(), safe_strcat()
│   ├── config.h          # config_load(), config_save(), config_color_from_name()
│   ├── ui.h              # ui_init(), ui_draw_code(), ui_draw_vars(), ui_draw_results(), ui_draw_status(), ui_draw_help(), ui_cleanup()
│   ├── clipboard.h       # clipboard_copy(), clipboard_available()
│   └── resize.h          # resize_handle()
├── src/                  # Implémentation
│   ├── expr.c            # Évaluateur d'expressions
│   ├── parser.c          # Analyseur syntaxique
│   ├── vm.c              # Machine virtuelle
│   ├── log.c             # Implémentation logging
│   ├── main.c            # CLI, chargement fichier, orchestration, boucle événementielle
│   ├── utils.c           # Utilitaires de chaînes
│   ├── config.c          # Configuration INI utilisateur
│   ├── ui.c              # Dessin ncurses complet (panneaux, coloration, statut, aide, sélection)
│   ├── clipboard.c       # Presse-papiers système (xclip/pbcopy)
│   └── resize.c          # Gestion redimensionnement terminal (SIGWINCH)
├── tests/                # Tests unitaires et d'intégration
│   ├── support/          # Framework de test maison
│   │   ├── test_framework.h
│   │   └── test_framework.c
│   ├── test_expr.c       # Tests expressions (62 cas)
│   ├── test_parser.c     # Tests parser (42 cas)
│   ├── test_vm.c         # Tests VM (76 cas)
│   ├── test_log.c        # Tests logging (7 cas)
│   ├── test_config.c     # Tests configuration (7 cas)
│   ├── integration.sh    # Tests d'intégration du mode batch (codes de sortie)
│   ├── fuzz_parser.c     # Harnais de fuzzing libFuzzer (make fuzz)
│   └── test_runner.c     # Runner principal
├── data/                 # Exemples de pseudo-code
│   ├── 01_…32_*.txt      # Série ordonnée (catalogue : data/README.md)
│   └── README.md         # Catalogue des exemples et résultats attendus
├── docs/
│   ├── USER_GUIDE.md     # Guide utilisateur
│   └── DEVELOPER_GUIDE.md # Ce document
├── Makefile
├── .clang-format         # Configuration clang-format (LLVM, 2 espaces, 100 col)
├── .clang-tidy           # Configuration clang-tidy
├── AGENTS.md             # Standards de tests et conventions
├── .markdownlint.json    # Configuration markdownlint
└── build/                # Artefacts de compilation (généré)
```

## Compilation

```bash
# Build principal
make

# Nettoyage
make clean
```

Le binaire principal est généré dans `build/algo`. Les objets et binaires sont dans `build/`.

## Tests unitaires

```bash
# Lancer tous les tests unitaires (468 assertions)
make test

# Tests d'intégration du mode batch (binaire réel, codes de sortie)
make test-integration

# Smoke test de l'interface ncurses dans un pseudo-terminal (python3)
make test-ui

# Couverture de lignes (gcov, hors main.c)
make coverage

# Tests avec AddressSanitizer + UBSan
make sanitize
```

Le framework de test est maison (`tests/support/`). Chaque module a son fichier de test (`test_<module>.c`). Les tests suivent le pattern AAA (Arrange, Act, Assert) avec les macros `ASSERT_EQ_INT`, `ASSERT_EQ_STR`, `ASSERT_GT`.

Les tests sont isolés : `test_reset_app()` est appelé automatiquement avant chaque `TEST_CASE` pour réinitialiser l'état `App`.

Les tests d'intégration (`tests/integration.sh`, cible `make test-integration`)
exécutent le binaire réel en mode batch et vérifient stdout **et** code de
sortie : c'est le seul endroit qui couvre `main.c` (chemin batch et CLI).
L'interface ncurses est couverte par un smoke test pty (`tests/ui_smoke.py`,
cible `make test-ui`) : écran initial, lancement automatique, résultat
affiché, sortie propre — sans tests unitaires dédiés à ncurses.

### Fuzzing (parseur + VM)

Le harnais `tests/fuzz_parser.c` joue chaque entrée comme un programme
pseudo-code complet (parsing puis exécution batch avec budget
d'étapes borné) sous libFuzzer/AddressSanitizer :

```bash
make fuzz   # nécessite clang (libFuzzer), 30 s, corpus initial = data/
```

Les entrées fautives éventuelles sont écrites dans
`build/fuzz_corpus/` (et le cas échéant un rapport `crash-*`).
En CI, le fuzzing tourne dans un job dédié sur push et chaque semaine
lundi (hors PR, pour garder un retour rapide) : voir
[la section CI](#intégration-continue-ci). Pour reproduire un crash sans
libFuzzer, compiler le harnais en mode autonome (gcc suffit) et lui
fournir l'entrée fautive sur stdin :

```bash
gcc -DFUZZ_STANDALONE -Iinclude -fsanitize=address,undefined \
  tests/fuzz_parser.c src/expr.c src/parser.c src/vm.c src/log.c \
  src/utils.c src/config.c -o /tmp/fuzz_harness -lncurses
/tmp/fuzz_harness < build/fuzz_corpus/crash-xxxxxxxx
```

Premiers résultats (décembre 2026) : deux `stack-buffer-overflow` dans
les copies non bornées des tokens de la boucle `Pour` (`parser.c`) et
une récursion d'expression non bornée (`expr.c`) — corrigés, avec tests
de régression (imbrication profonde, longs tokens). Le fuzzing complète
les tests unitaires : il explore des entrées adverses que les cas
écrits à la main ne couvrent pas, en particulier sur le parseur.

### Couverture par module

| Module | Fichier de test | Cas | Contenu |
| ------ | --------------- | --- | ------- |
| `expr.c` | `test_expr.c` | 62 | Littéraux, opérateurs dont `and/or/not`, comparaisons, concaténation, gardes `/ 0` et `% 0`, erreurs de type, débordements entiers, court-circuit `et/ou`, imbrication profonde |
| `parser.c` | `test_parser.c` | 42 | Classification dont `Si/TantQue/Jusqu'a` avec `=`, normalisation EN→FR, matching typé et diagnostics de blocs, dépassement de `MAX_STMTS` |
| `vm.c` | `test_vm.c` | 76 | Assignation typée, boucles (dont pas invalide et longs tokens), conditions, E/S batch (`Lire` : EOF, invalide, virgule décimale, débordement), plafond d'étapes, dépassements `MAX_VARS` et tampon de résultats, mode strict, `Afficher` avec virgules en chaîne, types accentués via `Lire`, programmes anglais, **réinitialisation `FOR` dans boucles externes** |
| `log.c` | `test_log.c` | 7 | Initialisation, niveaux, timestamp, NULL |
| `config.c` | `test_config.c` | 7 | Valeurs par défaut, aller-retour de toutes les couleurs, repli blanc, chargement INI personnalisé, création du fichier par défaut (répertoires inclus) |
| **Total** | | **194** | (460 assertions au compteur du runner) |

`utils.c`, `ui.c`, `clipboard.c`, `resize.c` n'ont pas de fichiers de test dédiés : ils sont couverts indirectement via `expr`/`vm` et les tests d'intégration (`make test-integration`) et UI smoke (`make test-ui`). La couverture de lignes (`make coverage`, gcov) atteint ~92 % sur les modules testés, `main.c` exclu — elle ne garantit pas les combinaisons sémantiques (ex. `Si` + opérateur `=`), d'où les tests d'exécution de bout en bout dans `test_vm.c`.

### Écrire un nouveau test

```c
/**
 * @brief Description courte du test
 * @details Détails sur ce que fait le test
 */
static void test_nom_du_test(void)
{
  // Given
  const char *input = "42";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 42);
}
```

Enregistrer dans le `TEST_SUITE` correspondant :

```c
TEST_SUITE(expr_tests)
{
  TEST_CASE(test_nom_du_test);
}
```

## Qualité du code

```bash
# Formatage (clang-format)
make format

# Analyse statique (clang-tidy, utilise .clang-tidy)
make lint

# Analyse statique (cppcheck)
make cppcheck

# Toutes les vérifications
make quality
```

Le CI GitHub Actions exécute `make format && git diff --exit-code` pour vérifier que le code est déjà formaté.

### Cibles Makefile

| Cible | Description |
| ------- | ------------- |
| `make` | Compilation du binaire principal |
| `make clean` | Suppression de `build/` |
| `make run` | Exécution interactive sur `data/04_table_multiplication_paires_pour.txt` |
| `make run-log` | Exécution avec journalisation |
| `make run-batch` | Exécution batch sur `data/04_table_multiplication_paires_pour.txt` |
| `make test` | Lancement de tous les tests unitaires |
| `make test-integration` | Tests d'intégration batch (`tests/integration.sh`) |
| `make test-ui` | Smoke test ncurses dans un pty (`tests/ui_smoke.py`) |
| `make coverage` | Rapport de couverture gcov par module |
| `make quality` | format + lint + cppcheck + sanitize |
| `make format` | clang-format sur tous les fichiers |
| `make lint` | clang-tidy avec `.clang-tidy` |
| `make cppcheck` | cppcheck avec `--enable=all` |
| `make sanitize` | Build + tests avec ASan + UBSan (exécute aussi `algo-san`) |
| `make fuzz` | Fuzzing libFuzzer du parseur + VM (nécessite clang, 30 s) |

## Intégration continue (CI)

Le projet utilise **GitHub Actions** (`.github/workflows/ci.yml`) avec les jobs :

- `build-and-test` — étapes séquentielles : build, `make test` (468 assertions),
  `make test-integration` (codes de sortie batch), `make test-ui`
  (smoke ncurses pty), format bloquant
  (`make format && git diff --exit-code`), lint **bloquant**
  (`WarningsAsErrors: '*'` dans `.clang-tidy`, code de sortie propagé),
  `cppcheck`, `make sanitize`, `make coverage`, `markdownlint` ;
- `sanitize-from-clean` — `make clean && make sanitize` en job autonome,
  pour que la cible `sanitize` fonctionne depuis un arbre propre sans
  dépendre de l'ordre des étapes du job principal ;
- `test-matrix` — build + tests unitaires sous `gcc` et `clang` ;
- `fuzz` — `make fuzz` (libFuzzer/ASan, 30 s) sur push et chaque semaine
  lundi 06:00 UTC, hors PR.

Les actions sont épinglées par SHA de commit (`actions/checkout@11bd719…`
= v4.2.2). Le workflow se déclenche aussi chaque semaine (lundi 06:00 UTC)
et manuellement (`workflow_dispatch`).

Le workflow se déclenche sur chaque `push` et `pull_request` vers `main`
(la branche `develop`, déclarée dans le workflow, n'existe pas encore).

## Conventions

Voir `AGENTS.md` pour les standards complets. Résumé :

- **Cartouche de fichier** obligatoire (`@file`, `@brief`, `@details`)
- **Commentaire de fonction** obligatoire (`@brief`, `@details`)
- **Pattern AAA** dans les tests (Given / When / Then)
- **1 fonction par scénario de test**
- **Un fichier de test par module**
- **Accolades obligatoires** sur toutes les structures de contrôle (`if`, `else if`, `else`, `for`, `while`, `do-while`) — même pour une seule instruction (lint `readability-braces-around-statements`, `readability-inconsistent-ifelse-braces` traités comme erreurs via `-warnings-as-errors`)
- Formatage : LLVM, 2 espaces, 100 colonnes, Allman braces
- Documentation : format Markdown, validée par `markdownlint`
