# Guide utilisateur

Interpréteur de pseudo-code avec interface ncurses interactive et mode batch.

---

## Table des matières

- [Fonctionnalités](#fonctionnalités)
- [Installation](#installation)
- [Syntaxe du pseudo-code](#syntaxe-du-pseudo-code)
- [Exécution](#exécution)
- [Interface interactive](#interface-interactive)
- [Configuration](#configuration)
- [Mode batch](#mode-batch)
- [Exemples](#exemples)

---

## Fonctionnalités

- **Variables typées** : entier, réel, chaîne, booléen
- **Structures de contrôle** : `Si/Alors/Sinon/FinSi`, `TantQue/Faire/FinTantQue`,
  `Pour/FinPour`, `Repeter/Jusqu'a`
- **Opérateurs** : arithmétiques (`+ - * / %`), comparaison (`= <> < > <= >=`),
  logique (`et`, `ou`, `non`)
- **Concaténation de chaînes** avec `+`
- **Entrées/sorties** : `Afficher`, `Lire`
- **Mots-clés bilingues** : français et anglais
- **Mode strict** : détection des variables non déclarées
- **Journalisation** : fichier de log avec horodatage et niveaux (INFO/WARN/ERROR/TRACE)

## Installation

### Prérequis

- `gcc` ou `clang`
- `libncurses-dev` (ou `ncurses-devel`)
- `make`

### Compilation

```bash
make
```

Le binaire est généré dans `build/algo`.

## Syntaxe du pseudo-code

```text
Algorithm NomAlgorithme
Variable x, y : integer
Variable s : real
Variable nom : string
Variable ok : boolean
Begin
    x <- 42
    s <- 3.14
    nom <- "Alice"
    ok <- Vrai

    Si x > 0 Alors
        Afficher "x positif"
    Sinon
        Afficher "x négatif"
    FinSi

    Pour i de 1 a 10 pas 2
        y <- y + i
    FinPour

    TantQue x > 0 Faire
        x <- x - 1
    FinTantQue

    Repeter
        Afficher "boucle"
    Jusqu'a x < 0

    Lire x
    Afficher "Résultat: ", x
End
```

### Types

| Mot-clé | Type | Alias anglais |
| --------- | ------ | --------------- |
| `entier` | Entier | `integer` |
| `reel` | Réel | `real`, `double` |
| `chaine` | Chaîne | `string` |
| `booleen` | Booléen | `boolean` |

Les formes accentuées `réel`, `chaîne` et `booléen` sont également acceptées.

#### Règles de typage

Une variable garde le type de sa déclaration. À l'assignation, seules les
conversions sans perte sont acceptées : un entier peut être affecté à un
réel, et un réel de valeur entière (ex. `6.0`) à un entier. Toute autre
combinaison (chaîne vers entier, réel non entier vers entier, entier vers
booléen ou chaîne…) est une **erreur comptée** : la variable conserve sa
valeur précédente. Il en va de même pour les opérations incompatibles —
arithmétique sur une chaîne ou un booléen (`"a" - "b"`, `Vrai + 1`),
`%` sur un réel, comparaison entre types différents (`"a" = 1`),
condition de type chaîne — qui produisent un résultat neutre (`0`/`Faux`)
avec erreur comptée, jamais de valeur silencieuse. Exception : `+` avec
au moins une chaîne est la concaténation. Les bornes d'une boucle `Pour`
doivent être des entiers, et son pas (`pas …`) un entier non nul : un pas
nul ou non numérique est une erreur comptée dès le parsing (un pas de
`1` est alors appliqué pour que l'exécution termine).

Les opérateurs `et`/`ou` sont en **court-circuit** : si le membre gauche
décide déjà du résultat (`Faux et …`, `Vrai ou …`), le membre droit n'est
pas évalué et ses erreurs éventuelles (division par zéro, variable
indéfinie…) ne sont pas comptées.

Un entier qui dépasse les bornes (addition, multiplication, littéral,
`Lire`) **sature** à la valeur extrême avec une erreur comptée, au lieu
de basculer silencieusement en négatif. En mode batch, chaque erreur
comptée fait passer le code de sortie à `1` (voir
[Mode batch](#mode-batch)).

`Lire` valide la saisie selon le type déclaré : un texte non numérique
est une erreur comptée (valeur `0`), la virgule décimale est acceptée
pour les réels (`3,14`), et les booléens lisent `Vrai`/`Faux`/`True`/
`False` ou un nombre (0 = faux). En mode batch, une fin de fichier (EOF)
sur stdin est une erreur comptée qui **arrête l'exécution**, pas une
valeur devinée.

### Mots-clés principaux

| Français | Anglais | Description |
| ---------- | --------- | ------------- |
| `Algorithme` | `Algorithm` | Déclaration de l'algorithme |
| `Variable` | `Declare` | Déclaration de variable(s) |
| `Debut` | `Begin` | Début du bloc principal |
| `Fin` | `End` | Fin du bloc principal |
| `Si … Alors` | `If … Then` | Condition |
| `Sinon` | `Else` | Branche alternative |
| `FinSi` | `EndIf` | Fin de condition |
| `Pour … de … a …` | `For … from … to …` | Boucle Pour |
| `FinPour` | `EndFor`, `Next` | Fin de boucle Pour |
| `TantQue … Faire` | `While … Do` | Boucle TantQue |
| `FinTantQue` | `EndWhile` | Fin de boucle TantQue |
| `Repeter` | `Repeat` | Boucle Repeter |
| `Jusqu'a` | `Until` | Condition de sortie |
| `Afficher` | `Output` | Affichage (expressions séparées par virgule) |
| `Lire` | `Read` | Saisie utilisateur |
| `pas` | `step` | Pas de la boucle Pour (optionnel) |

### Opérateurs

| Catégorie | Opérateurs |
| ----------- | ----------- |
| Arithmétiques | `+`, `-`, `*`, `/`, `%` |
| Comparaison | `=`, `<>`, `<`, `>`, `<=`, `>=` |
| Logiques | `et` (and), `ou` (or), `non` (not) |
| Concaténation | `+` (entre chaînes) |

Les formes anglaises `and`, `or` et `not` sont également acceptées comme
synonymes de `et`, `ou` et `non`.

La division `/` produit toujours un réel (`7 / 2` vaut `3.5`, même entre
entiers) ; le modulo `%` est l'entier du reste (`7 % 2` vaut `1`) — une
division ou un modulo par zéro signale une erreur et vaut `0`. Le modulo
exige deux entiers. Entiers hors limites, opérations sur types
incompatibles et conditions de type chaîne sont des erreurs comptées
(voir [Règles de typage](#règles-de-typage)).

`Afficher` évalue chaque argument séparé par une virgule hors chaîne et hors
parenthèses : `Afficher "a,b", ("x,y")` affiche deux arguments, `a,b` et
`x,y`, sans découper les chaînes.

### Valeurs booléennes

`Vrai` / `True` / `Faux` / `False`

## Exécution

```bash
# Exécution interactive sur l'exemple 04
make run

# Exécution avec journalisation
make run-log

# Exécution batch (sans interface, sortie sur stdout)
make run-batch
```

Ou directement :

```bash
# Mode interactif
./build/algo data/04_table_multiplication_paires_pour.txt

# Mode batch
./build/algo --batch data/04_table_multiplication_paires_pour.txt

# Avec journalisation
./build/algo --log trace.log data/04_table_multiplication_paires_pour.txt

# Mode strict (erreurs sur variables non déclarées)
./build/algo --strict data/04_table_multiplication_paires_pour.txt

# Plafond d'étapes d'exécution (0 = illimité, défaut 1000000)
./build/algo --batch --max-steps 100000 data/04_table_multiplication_paires_pour.txt

# Aide
./build/algo --help
```

## Interface interactive

| Touche | Action |
| -------- | -------- |
| `Tab` / `Shift+Tab` | Changer le panneau actif (Code → Variables → Résultats) |
| `↑` / `↓` | Défiler le panneau actif (ligne par ligne) |
| `Shift+↑` / `Shift+↓` | Sélectionner du texte (étendre la sélection) |
| `Page↑` / `Page↓` | Défiler le panneau actif (page par page) |
| `Origine` / `Fin` | Aller au début / à la fin du panneau actif |
| `Ctrl+C` | Copier la sélection dans le presse-papier |
| `Échap` | Effacer la sélection |
| `Espace` | Exécuter une étape |
| `a` | Lancer l'auto-exécution |
| `p` | Pause / reprise |
| `r` | Replay (réinitialiser) |
| `+` / `-` | Accélérer / ralentir |
| `1` / `2` / `3` | Copier tout le code / variables / résultats dans le presse-papier |
| `h` / `?` | Afficher l'aide complète (fenêtre modale) |
| `q` | Quitter |

La barre de statut affiche maintenant l'essentiel : panneau actif, vitesse, PC, mode strict.
L'aide complète (tous les raccourcis, navigation, exécution, presse-papier) s'affiche via `h` ou `?`
dans une fenêtre modale centrée. Fermez-la avec n'importe quelle touche.

L'interface affiche trois panneaux : le code (avec surbrillance de la ligne courante
et des mots-clés français et anglais), les variables et leurs valeurs, les
résultats (sorties `Afficher`). Le panneau actif est indiqué en gras dans son
titre avec l'indicateur `^v`. Les lignes sélectionnées apparaissent en vidéo
inverse. Les raccourcis `1`/`2`/`3` copient **tout** le contenu du panneau
correspondant, tandis que `Ctrl+C` ne copie que la **sélection en cours**
(presse-papier système via `xclip` sous Linux, `pbcopy` sous macOS ; sans effet
si aucun des deux n'est installé).

Tous les raccourcis sont personnalisables via la section `[shortcuts]` de
`config.ini` (ex: `key_step=space`, `key_run=a`, `key_pause=p`, `key_reset=r`,
`key_quit=q`). L'aide affiche les touches effectives selon votre configuration.

## Configuration

Au premier lancement interactif, un fichier de configuration est créé avec
les valeurs par défaut dans `$XDG_CONFIG_HOME/pseudo/config.ini` si la
variable `XDG_CONFIG_HOME` est définie, sinon dans
`$HOME/.config/pseudo/config.ini`. Il est relu à chaque démarrage
interactif ; les modifications sont prises en compte au lancement suivant.
Le mode batch ne lit pas ce fichier.

```ini
[colors]
code_fg=blue
code_bg=black
var_fg=green
var_bg=black
result_fg=yellow
result_bg=black
status_fg=white
status_bg=black
kw_fg=cyan
kw_bg=black
type_fg=magenta
type_bg=black
str_fg=green
str_bg=black
num_fg=yellow
num_bg=black
op_fg=red
op_bg=black
var_fg2=white
var_bg2=black
bool_fg=cyan
bool_bg=black
builtin_fg=magenta
builtin_bg=black
comment_fg=blue
comment_bg=black

[shortcuts]
```

Les valeurs de couleur acceptées sont `black`, `red`, `green`, `yellow`,
`blue`, `magenta`, `cyan` et `white` (toute autre valeur retombe sur blanc).
Chaque raccourci est un caractère unique, sauf `space` pour la barre
d'espace (`step`). Si le fichier est absent, il est régénéré avec les
défauts ci-dessus.

**Coloration syntaxique** (section `[colors]`): l'interface interactive
utilise 13 paires de couleurs pour la coloration du code, toutes
configurables :

| Option | Défaut | Éléments concernés |
| -------- | ------- | ------------------- |
| `code_fg` / `code_bg` | blue / black | Panneau code (arrière-plan) |
| `var_fg` / `var_bg` | green / black | Panneau variables |
| `result_fg` / `result_bg` | yellow / black | Panneau résultats |
| `status_fg` / `status_bg` | white / black | Barre de statut |
| `kw_fg` / `kw_bg` | cyan / black | Mots-clés de contrôle (`Si`, `Alors`, `TantQue`, `Pour`, `Repeter`, `Variable`, `Afficher`, `Lire`, etc.) |
| `type_fg` / `type_bg` | magenta / black | Noms de types (`entier`, `reel`, `chaine`, `booleen`, `integer`, `real`, `string`, `boolean`) |
| `str_fg` / `str_bg` | green / black | Chaînes littérales (`"texte"`) |
| `num_fg` / `num_bg` | yellow / black | Nombres (entiers, réels, notation scientifique) |
| `op_fg` / `op_bg` | red / black | Opérateurs (`<-`, `<>`, `<=`, `>=`, `+`, `-`, `*`, `/`, `%`, `=`, `<`, `>`) |
| `var_fg2` / `var_bg2` | white / black | Identificateurs de variables |
| `bool_fg` / `bool_bg` | cyan / black | Booléens (`Vrai`, `Faux`, `True`, `False`) |
| `builtin_fg` / `builtin_bg` | magenta / black | Opérateurs logiques en mots (`et`, `ou`, `non`, `and`, `or`, `not`, `mod`) |
| `comment_fg` / `comment_bg` | blue / black | Commentaires (`#`, `//`) |

Note : les touches `1`/`2`/`3` (presse-papier) et `+`/`-` (vitesse) ne sont
pas reconfigurables, et la barre de statut affiche toujours les touches par
défaut même si elles sont personnalisées — les raccourcis reconfigurés
sont bien actifs, seul leur affichage n'est pas mis à jour.

## Mode batch

Le mode `--batch` exécute l'algorithme sans interface ncurses et affiche les sorties
`Afficher` sur stdout. Les instructions `Lire` lisent depuis stdin. Idéal pour les
tests automatisés et les pipelines CI.

```bash
echo "42" | ./build/algo --batch mon_algo.txt
```

Ici, `"42"` est envoyé sur stdin et lu par l'instruction `Lire x` du pseudo-code.
La valeur `42` est affectée à la variable `x`.

Le code de sortie du mode batch vaut `0` si aucune erreur n'a été détectée
(parsing ou exécution : variable non déclarée en mode `--strict`, division ou
modulo par zéro, erreur de type, débordement entier, bloc non fermé ou
orphelin…), et `1` sinon, avec un résumé
du nombre d'erreurs sur stderr. Cela permet de conditionner un pipeline CI,
par exemple :

```bash
./build/algo --batch --strict mon_algo.txt > sortie.txt || echo "échec"
```

Un plafond d'étapes d'exécution garantit la terminaison, même sur une
boucle infinie : par défaut `1000000` étapes, modifiable par
`--max-steps n` (`0` = illimité). Le dépassement du plafond est une erreur
comptée (code de sortie `1`). Les `Lire` sur une entrée épuisée (EOF)
sont aussi des erreurs comptées qui arrêtent l'exécution.

## Exemples

Seize exemples numérotés sont fournis dans `data/` (`01_…` à `16_…`), de
l'algorithme le plus court au programme complet combinant toutes les
structures.

Le catalogue détaillé — notions couvertes par chaque fichier, entrées à
fournir sur stdin en mode batch et résultats attendus — se trouve dans
[`data/README.md`](../data/README.md), qui fait foi pour les exemples.
