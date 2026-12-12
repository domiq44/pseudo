# ---------------------------------------------------------------------------
# Makefile — Interpréteur de pseudo-code (algo_pseudo_code)
# ---------------------------------------------------------------------------
# Variables de configuration (surchargeables depuis l'environnement ou la
# ligne de commande : make CC=clang CFLAGS=...)
#
# Compilation par objets : chaque module est compilé une fois dans
# build/obj/ (variantes san/cov/test dans des répertoires séparés), avec
# dépendances d'en-têtes générées par -MMD. make -j fonctionne.
# ---------------------------------------------------------------------------

CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -std=c11 -D_GNU_SOURCE -Iinclude -Itests/support
LDFLAGS ?= -lncurses -ltinfo

# Répertoire de sortie des artefacts de build (isolé des sources)
BUILD_DIR := build

# Fichiers sources de production et cœur (hors point d'entrée)
SRC = src/expr.c src/parser.c src/vm.c src/log.c src/main.c src/utils.c src/config.c src/ui.c src/clipboard.c src/resize.c
CORE_SRC = $(filter-out src/main.c,$(SRC))

# Fichiers de tests
TEST_SUPPORT = tests/support/test_framework.c
TESTS = tests/test_expr.c tests/test_parser.c tests/test_vm.c tests/test_log.c tests/test_config.c tests/test_ui.c tests/test_clipboard.c tests/test_resize.c
TEST_RUNNER = tests/test_runner.c

# En-têtes publics soumis au formatage
HEADERS = include/app.h include/expr.h include/parser.h include/vm.h include/log.h include/utils.h include/config.h include/ui.h include/clipboard.h include/resize.h

# Objets par variante (un répertoire par ensemble de drapeaux)
OBJ_DIR       := $(BUILD_DIR)/obj
OBJ_TEST_DIR  := $(BUILD_DIR)/obj-test
SAN_DIR       := $(BUILD_DIR)/obj-san
SAN_TEST_DIR  := $(BUILD_DIR)/obj-test-san
COV_DIR       := $(BUILD_DIR)/obj-cov
COV_TEST_DIR  := $(BUILD_DIR)/obj-test-cov

PROD_OBJS      := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(SRC))
CORE_OBJS      := $(patsubst src/%.c,$(OBJ_DIR)/%.o,$(CORE_SRC))
TEST_OBJS      := $(patsubst tests/%.c,$(OBJ_TEST_DIR)/%.o,$(TESTS) $(TEST_RUNNER)) \
                  $(OBJ_TEST_DIR)/test_framework.o
SAN_PROD_OBJS  := $(patsubst src/%.c,$(SAN_DIR)/%.o,$(SRC))
SAN_CORE_OBJS  := $(patsubst src/%.c,$(SAN_DIR)/%.o,$(CORE_SRC))
SAN_TEST_OBJS  := $(patsubst tests/%.c,$(SAN_TEST_DIR)/%.o,$(TESTS) $(TEST_RUNNER)) \
                  $(SAN_TEST_DIR)/test_framework.o
COV_CORE_OBJS  := $(patsubst src/%.c,$(COV_DIR)/%.o,$(CORE_SRC))
COV_TEST_OBJS  := $(patsubst tests/%.c,$(COV_TEST_DIR)/%.o,$(TESTS) $(TEST_RUNNER)) \
                  $(COV_TEST_DIR)/test_framework.o

ALL_OBJ_DIRS := $(BUILD_DIR)/tests $(OBJ_DIR) $(OBJ_TEST_DIR) $(SAN_DIR) \
                $(SAN_TEST_DIR) $(COV_DIR) $(COV_TEST_DIR)

# Drapeaux des variantes
SAN_CFLAGS = $(CFLAGS) -fsanitize=address,undefined -g
COV_CFLAGS = $(CFLAGS) -fprofile-arcs -ftest-coverage
COV_LDFLAGS = $(LDFLAGS) -lgcov

# ---------------------------------------------------------------------------
# Cibles principales
# ---------------------------------------------------------------------------

.PHONY: all clean run test test-integration test-ui quality format lint cppcheck sanitize coverage fuzz

# Build par défaut : binaire principal
all: $(BUILD_DIR)/algo

# Répertoires objets (créés une seule fois, sûrs en parallèle)
$(ALL_OBJ_DIRS):
	mkdir -p $@

# --- Variante normale -------------------------------------------------------
$(OBJ_DIR)/%.o: src/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_TEST_DIR)/%.o: tests/%.c | $(OBJ_TEST_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_TEST_DIR)/test_framework.o: $(TEST_SUPPORT) | $(OBJ_TEST_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# --- Variante sanitize (ASan/UBSan) -----------------------------------------
$(SAN_DIR)/%.o: src/%.c | $(SAN_DIR)
	$(CC) $(SAN_CFLAGS) -MMD -MP -c $< -o $@

$(SAN_TEST_DIR)/%.o: tests/%.c | $(SAN_TEST_DIR)
	$(CC) $(SAN_CFLAGS) -MMD -MP -c $< -o $@

$(SAN_TEST_DIR)/test_framework.o: $(TEST_SUPPORT) | $(SAN_TEST_DIR)
	$(CC) $(SAN_CFLAGS) -MMD -MP -c $< -o $@

# --- Variante couverture (gcov) ---------------------------------------------
$(COV_DIR)/%.o: src/%.c | $(COV_DIR)
	$(CC) $(COV_CFLAGS) -MMD -MP -c $< -o $@

$(COV_TEST_DIR)/%.o: tests/%.c | $(COV_TEST_DIR)
	$(CC) $(COV_CFLAGS) -MMD -MP -c $< -o $@

$(COV_TEST_DIR)/test_framework.o: $(TEST_SUPPORT) | $(COV_TEST_DIR)
	$(CC) $(COV_CFLAGS) -MMD -MP -c $< -o $@

# Dépendances d'en-têtes générées (-MMD) : recompile seulement ce qui change
-include $(PROD_OBJS:.o=.d) $(TEST_OBJS:.o=.d) \
         $(SAN_PROD_OBJS:.o=.d) $(SAN_TEST_OBJS:.o=.d) \
         $(COV_CORE_OBJS:.o=.d) $(COV_TEST_OBJS:.o=.d)

# Édition de liens du binaire principal
$(BUILD_DIR)/algo: $(PROD_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(PROD_OBJS) -o $@ $(LDFLAGS)

# Édition de liens du runner de tests (cœur sans main.c)
$(BUILD_DIR)/tests/test_runner: $(CORE_OBJS) $(TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(CORE_OBJS) $(TEST_OBJS) -o $@ $(LDFLAGS)

# Nettoyage complet des artefacts
clean:
	rm -rf $(BUILD_DIR)

# ---------------------------------------------------------------------------
# Cibles d'exécution
# ---------------------------------------------------------------------------

run: $(BUILD_DIR)/algo
	./$(BUILD_DIR)/algo data/04_table_multiplication_paires_pour.txt

run-log: $(BUILD_DIR)/algo
	./$(BUILD_DIR)/algo --log trace.log data/04_table_multiplication_paires_pour.txt

run-batch: $(BUILD_DIR)/algo
	./$(BUILD_DIR)/algo --batch data/04_table_multiplication_paires_pour.txt

# ---------------------------------------------------------------------------
# Cibles de tests et qualité
# ---------------------------------------------------------------------------

test: $(BUILD_DIR)/tests/test_runner
	./$(BUILD_DIR)/tests/test_runner

# Tests d'intégration du mode batch (codes de sortie + stdout du binaire)
test-integration: $(BUILD_DIR)/algo
	sh tests/integration.sh ./$(BUILD_DIR)/algo

# Smoke test de l'interface ncurses dans un pseudo-terminal (python3)
test-ui: $(BUILD_DIR)/algo
	python3 tests/ui_smoke.py ./$(BUILD_DIR)/algo

# Toutes les vérifications qualité (format, lint, analyse statique, sanitize)
quality: format lint cppcheck sanitize

# Formatage du code (clang-format)
format:
	clang-format -i $(SRC) $(HEADERS) $(TESTS) $(TEST_RUNNER) $(TEST_SUPPORT) tests/support/test_framework.h tests/fuzz_parser.c

# Analyse statique (clang-tidy) — utilise .clang-tidy
lint:
	clang-tidy $(SRC) -- -std=c11 -D_GNU_SOURCE -Iinclude

# Analyse statique (cppcheck)
cppcheck:
	cppcheck --enable=all --std=c11 -I include --suppress=missingIncludeSystem $(SRC)

# Compilation et exécution avec AddressSanitizer + UBSan (objets dédiés)
sanitize: $(BUILD_DIR)/algo-san $(BUILD_DIR)/tests/test_runner-san
	./$(BUILD_DIR)/tests/test_runner-san
	./$(BUILD_DIR)/algo-san --batch data/04_table_multiplication_paires_pour.txt > /dev/null

$(BUILD_DIR)/algo-san: $(SAN_PROD_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(SAN_CFLAGS) $(SAN_PROD_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/tests/test_runner-san: $(SAN_CORE_OBJS) $(SAN_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(SAN_CFLAGS) $(SAN_CORE_OBJS) $(SAN_TEST_OBJS) -o $@ $(LDFLAGS)

# Fuzzing du parseur + VM (libFuzzer/AddressSanitizer, corpus data/)
# Compilation monolithique : libFuzzer impose son propre main et ses
# drapeaux d'instrumentation, distincts des objets des autres variantes.
fuzz:
	mkdir -p $(BUILD_DIR)/fuzz_corpus
	clang -std=c11 -D_GNU_SOURCE -Iinclude -g -O1 -fsanitize=fuzzer,address,undefined \
		tests/fuzz_parser.c $(CORE_SRC) -o $(BUILD_DIR)/fuzz_parser $(LDFLAGS)
	./$(BUILD_DIR)/fuzz_parser $(BUILD_DIR)/fuzz_corpus data -max_total_time=30 -rss_limit_mb=512

# ---------------------------------------------------------------------------
# Couverture de code (gcov, objets dédiés dans build/obj-cov)
# ---------------------------------------------------------------------------

$(BUILD_DIR)/tests/test_runner-cov: $(COV_CORE_OBJS) $(COV_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(COV_CFLAGS) $(COV_CORE_OBJS) $(COV_TEST_OBJS) -o $@ $(COV_LDFLAGS)

coverage: $(BUILD_DIR)/tests/test_runner-cov
	./$(BUILD_DIR)/tests/test_runner-cov
	@cd $(COV_DIR) && gcov --json -o . ../../src/expr.c ../../src/parser.c ../../src/vm.c ../../src/log.c ../../src/utils.c ../../src/config.c 2>&1 | grep -E '(^File|^Lignes|^Création|^Lignes exécutées)' || true
	@echo ""
	@echo "=== Résumé couverture par module ==="
	@for f in $(CORE_SRC); do \
		b=$$(basename $$f .c); \
		for j in $(COV_DIR)/$$b.c.gcov.json.gz $(COV_DIR)/$$b.gcov.json.gz; do \
			if [ -f $$j ]; then \
				zcat $$j | python3 -c "import json,sys; d=json.load(sys.stdin); f=d['files'][0]; lines=f['lines']; covered=sum(1 for l in lines if l.get('count',0)>0); total=len(lines); pct=covered*100.0/total if total>0 else 0; print('{:10s} : {:4d} / {:4d} lignes ({:.1f}%)'.format('$$b', covered, total, pct))" 2>/dev/null || true; \
				break; \
			fi; \
		done; \
	done
	@echo ""
	@rm -f $(COV_DIR)/*.gcov.json.gz
