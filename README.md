# algo_pseudo_code

Interpréteur de pseudo-code avec interface ncurses interactive et mode batch.
Écrit en C11, couvert par des tests unitaires et d'intégration
(volumes et détails dans le [guide développeur](docs/DEVELOPER_GUIDE.md)).

---

## Documentation

- [Guide utilisateur](docs/USER_GUIDE.md) — Installation, syntaxe, exécution, interface, mode batch, exemples
- [Guide développeur](docs/DEVELOPER_GUIDE.md) — Architecture, structure, build, tests, qualité, CI, conventions
- [Standards du projet](PROJECT.md) — Couverture de tests, conventions de code, organisation des tests
- [Rôle de l'agent Kilo](AGENTS.md) — Comportement et attentes de l'agent Kilo dans ce workspace
- [Exemples](data/README.md) — Seize algorithmes numérotés, du plus court au programme complet

---

## Démarrage rapide

```bash
# Compilation
make

# Exécution interactive
make run

# Tests unitaires et d'intégration batch
make test
make test-integration
```

## Configuration

Au premier lancement interactif, un fichier de configuration est généré dans
`~/.config/pseudo/config.ini` (ou `$XDG_CONFIG_HOME/pseudo/config.ini`).
Son format et sa personnalisation sont décrits dans la
[section Configuration du guide utilisateur](docs/USER_GUIDE.md#configuration).

---

## Licence

Projet pédagogique, distribué sous licence MIT (voir [LICENSE](LICENSE)).
