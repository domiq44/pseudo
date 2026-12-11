/**
 * @file test_parser.c
 * @brief Tests unitaires pour le module de parsing (parser.c)
 * @details Couvre la classification, parsing des statements, matching de blocs
 */
#include "../../include/app.h"
#include "../../include/parser.h"
#include "support/test_framework.h"

/**
 * @brief Vérifie la classification d'une déclaration de variable
 * @details Teste que "Variable x : integer" est classé ST_DECL
 */
static void test_classify_decl(void)
{
  // Given
  const char* line = "Variable x : integer";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_DECL);
}

/**
 * @brief Vérifie la classification d'une assignation avec <-
 * @details Teste que "x <- 5" est classé ST_ASSIGN
 */
static void test_classify_assign_arrow(void)
{
  // Given
  const char* line = "x <- 5";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ASSIGN);
}

/**
 * @brief Vérifie la classification d'une assignation avec =
 * @details Teste que "x = 5" est classé ST_ASSIGN
 */
static void test_classify_assign_equal(void)
{
  // Given
  const char* line = "x = 5";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ASSIGN);
}

/**
 * @brief Vérifie la classification d'un Si
 * @details Teste que "Si x > 0 Alors" est classé ST_IF
 */
static void test_classify_if(void)
{
  // Given
  const char* line = "Si x > 0 Alors";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_IF);
}

/**
 * @brief Vérifie la classification d'un Si avec égalité
 * @details Teste que "Si x = 1 Alors" est classé ST_IF et non ST_ASSIGN
 *          (régression : la détection d'assignation par '=' précédait le
 *          test du mot-clé Si)
 */
static void test_classify_if_with_equality(void)
{
  // Given
  const char* line = "Si x = 1 Alors";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_IF);
}

/**
 * @brief Vérifie la classification d'un TantQue avec égalité
 * @details Teste que "TantQue x = 0 Faire" est classé ST_WHILE et non ST_ASSIGN
 */
static void test_classify_while_with_equality(void)
{
  // Given
  const char* line = "TantQue x = 0 Faire";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_WHILE);
}

/**
 * @brief Vérifie la classification d'un Jusqu'a avec égalité
 * @details Teste que "Jusqu'a x = 2" est classé ST_UNTIL et non ST_ASSIGN
 */
static void test_classify_until_with_equality(void)
{
  // Given
  const char* line = "Jusqu'a x = 2";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_UNTIL);
}

/**
 * @brief Vérifie la classification d'un Affichage contenant =
 * @details Teste que "Afficher \"a=b\"" est classé ST_PRINT : le '=' dans la
 *          chaîne littérale ne doit pas déclencher une assignation
 */
static void test_classify_print_with_equals_in_string(void)
{
  // Given
  const char* line = "Afficher \"a=b\"";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_PRINT);
}

/**
 * @brief Vérifie la classification d'un Repeat anglais
 * @details Teste que "Repeat" est classé ST_REPEAT (équivalent de "Repeter")
 */
static void test_classify_repeat_english(void)
{
  // Given
  const char* line = "Repeat";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_REPEAT);
}

/**
 * @brief Vérifie la classification d'un Until anglais
 * @details Teste que "Until x > 5" est classé ST_UNTIL (équivalent de "Jusqu'a")
 */
static void test_classify_until_english(void)
{
  // Given
  const char* line = "Until x > 5";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_UNTIL);
}

/**
 * @brief Vérifie la classification d'un Read anglais
 * @details Teste que "Read x" est classé ST_INPUT (équivalent de "Lire")
 */
static void test_classify_read_english(void)
{
  // Given
  const char* line = "Read x";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_INPUT);
}

/**
 * @brief Vérifie la classification de Sinon
 * @details Teste que "Sinon" est classé ST_ELSE
 */
static void test_classify_else(void)
{
  // Given
  const char* line = "Sinon";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ELSE);
}

/**
 * @brief Vérifie la classification de FinSi
 * @details Teste que "FinSi" est classé ST_ENDIF
 */
static void test_classify_endif(void)
{
  // Given
  const char* line = "FinSi";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ENDIF);
}

/**
 * @brief Vérifie la classification de TantQue
 * @details Teste que "TantQue x < 10 Faire" est classé ST_WHILE
 */
static void test_classify_while(void)
{
  // Given
  const char* line = "TantQue x < 10 Faire";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_WHILE);
}

/**
 * @brief Vérifie la classification de FinTantQue
 * @details Teste que "FinTantQue" est classé ST_ENDWHILE
 */
static void test_classify_endwhile(void)
{
  // Given
  const char* line = "FinTantQue";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ENDWHILE);
}

/**
 * @brief Vérifie la classification de Pour
 * @details Teste que "Pour i de 1 a 10" est classé ST_FOR
 */
static void test_classify_for(void)
{
  // Given
  const char* line = "Pour i de 1 a 10";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_FOR);
}

/**
 * @brief Vérifie la classification de FinPour
 * @details Teste que "FinPour" est classé ST_ENDFOR
 */
static void test_classify_endfor(void)
{
  // Given
  const char* line = "FinPour";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_ENDFOR);
}

/**
 * @brief Vérifie la classification de Repeter
 * @details Teste que "Repeter" est classé ST_REPEAT
 */
static void test_classify_repeat(void)
{
  // Given
  const char* line = "Repeter";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_REPEAT);
}

/**
 * @brief Vérifie la classification de Jusqu'à
 * @details Teste que "Jusqu'a x > 5" est classé ST_UNTIL
 */
static void test_classify_until(void)
{
  // Given
  const char* line = "Jusqu'a x > 5";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_UNTIL);
}

/**
 * @brief Vérifie la classification d'Afficher
 * @details Teste que "Afficher x" est classé ST_PRINT
 */
static void test_classify_print(void)
{
  // Given
  const char* line = "Afficher x";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_PRINT);
}

/**
 * @brief Vérifie la classification de Lire
 * @details Teste que "Lire x" est classé ST_INPUT
 */
static void test_classify_input(void)
{
  // Given
  const char* line = "Lire x";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_INPUT);
}

/**
 * @brief Vérifie le parsing d'une déclaration de variables
 * @details Teste que "Variable x, y : integer" crée 2 variables
 */
static void test_parse_decl_multiple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : integer\nBegin\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_EQ_INT(app.nstmts, 4); // Algorithm, Variable, Begin, End -> all non-empty lines
  // Actually Algorithm and Begin/End are NOP
  // Variable is ST_DECL
  ASSERT_EQ_INT(app.stmts[1].type, ST_DECL);
  ASSERT_EQ_INT(strcmp(app.stmts[1].expr, "Variable x, y : integer"), 0);
}

/**
 * @brief Vérifie le parsing d'une boucle Pour avec step
 * @details Teste que "Pour i de 1 a 10 pas 2" parse le step=2
 */
static void test_parse_for_with_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 10 pas 2\nFinPour\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  ASSERT_GT(for_idx, -1);
  ASSERT_EQ_INT(app.stmts[for_idx].step, 2);
  ASSERT_EQ_INT(strcmp(app.stmts[for_idx].start, "1"), 0);
  ASSERT_EQ_INT(strcmp(app.stmts[for_idx].end, "10"), 0);
}

/**
 * @brief Vérifie le matching IF/ELSE/ENDIF
 * @details Teste que les jump_false sont correctement définis
 */
static void test_parse_if_else_block(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nSinon\n  "
                    "y <- 2\nFinSi\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int if_idx = -1, else_idx = -1, endif_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_IF)
      if_idx = i;
    else if (app.stmts[i].type == ST_ELSE)
      else_idx = i;
    else if (app.stmts[i].type == ST_ENDIF)
      endif_idx = i;
  }
  ASSERT_GT(if_idx, -1);
  ASSERT_GT(else_idx, -1);
  ASSERT_GT(endif_idx, -1);
  // IF false -> else+1
  ASSERT_EQ_INT(app.stmts[if_idx].jump_false, else_idx + 1);
  // ELSE -> endif+1
  ASSERT_EQ_INT(app.stmts[else_idx].jump, endif_idx + 1);
}

/**
 * @brief Vérifie le matching WHILE/ENDWHILE
 * @details Teste que jump_false du WHILE pointe après ENDWHILE et jump du
 * ENDWHILE pointe vers WHILE
 */
static void test_parse_while_block(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nTantQue x < 5 Faire\n  x <- x + "
                    "1\nFinTantQue\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int while_idx = -1, endwhile_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_WHILE)
      while_idx = i;
    else if (app.stmts[i].type == ST_ENDWHILE)
      endwhile_idx = i;
  }
  ASSERT_GT(while_idx, -1);
  ASSERT_GT(endwhile_idx, -1);
  // WHILE false -> after ENDWHILE
  ASSERT_EQ_INT(app.stmts[while_idx].jump_false, endwhile_idx + 1);
  // ENDWHILE -> back to WHILE
  ASSERT_EQ_INT(app.stmts[endwhile_idx].jump, while_idx);
}

/**
 * @brief Vérifie le matching FOR/ENDFOR
 * @details Teste que jump du ENDFOR pointe vers FOR
 */
static void test_parse_for_block(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 "
                    "a 3\n  x <- x + i\nFinPour\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int for_idx = -1, endfor_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
      for_idx = i;
    else if (app.stmts[i].type == ST_ENDFOR)
      endfor_idx = i;
  }
  ASSERT_GT(for_idx, -1);
  ASSERT_GT(endfor_idx, -1);
  // ENDFOR -> back to FOR
  ASSERT_EQ_INT(app.stmts[endfor_idx].jump, for_idx);
}

/**
 * @brief Vérifie le matching REPEAT/UNTIL
 * @details Teste que jump de UNTIL pointe vers REPEAT+1 et repeat_idx pointe
 * vers REPEAT
 */
static void test_parse_repeat_until_block(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nRepeter\n  x <- x + 1\nJusqu'a x > 5\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int repeat_idx = -1, until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_REPEAT)
      repeat_idx = i;
    else if (app.stmts[i].type == ST_UNTIL)
      until_idx = i;
  }
  ASSERT_GT(repeat_idx, -1);
  ASSERT_GT(until_idx, -1);
  // UNTIL false -> REPEAT+1 (continue loop)
  ASSERT_EQ_INT(app.stmts[until_idx].jump, repeat_idx + 1);
  // UNTIL repeat_idx -> REPEAT
  ASSERT_EQ_INT(app.stmts[until_idx].repeat_idx, repeat_idx);
}

/**
 * @brief Vérifie la classification d'une ligne inconnue
 * @details Teste qu'une ligne sans mot-clé reconnu est classée ST_NOP
 */
static void test_classify_unknown(void)
{
  // Given
  const char* line = "Ceci est une ligne inconnue";

  // When
  int type = classify(line);

  // Then
  ASSERT_EQ_INT(type, ST_NOP);
}

/**
 * @brief Vérifie le parsing d'un Si sans FinSi (bloc non fermé)
 * @details Teste que jump_false reste à -1 quand ENDIF est absent
 */
static void test_parse_if_without_endif(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int if_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_IF)
    {
      if_idx = i;
      break;
    }
  }
  ASSERT_GT(if_idx, -1);
  // Pas de FinSi -> jump_false non défini (-1)
  ASSERT_EQ_INT(app.stmts[if_idx].jump_false, -1);
}

/**
 * @brief Vérifie le parsing d'un TantQue sans FinTantQue (bloc non fermé)
 * @details Teste que jump_false reste à -1 quand ENDWHILE est absent
 */
static void test_parse_while_without_endwhile(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nTantQue x < 5 Faire\n  x <- x + 1\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int while_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_WHILE)
    {
      while_idx = i;
      break;
    }
  }
  ASSERT_GT(while_idx, -1);
  // Pas de FinTantQue -> jump_false non défini (-1)
  ASSERT_EQ_INT(app.stmts[while_idx].jump_false, -1);
}

/**
 * @brief Vérifie le parsing d'une ligne vide (ignorée)
 * @details Teste qu'une ligne ne contenant que des espaces ne crée pas de statement
 */
static void test_parse_empty_line_ignored(void)
{
  // Given
  const char* src = "Algorithm Test\n\n   \nBegin\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  // Seulement Algorithm, Begin, End -> 3 statements (lignes vides ignorées)
  ASSERT_EQ_INT(app.nstmts, 3);
}

/**
 * @brief Vérifie le parsing d'un Pour sans FinPour (bloc non fermé)
 * @details Teste que jump_false reste à -1 quand ENDFOR est absent
 */
static void test_parse_for_without_endfor(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 a 3\n  x <- x + i\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int for_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_FOR)
    {
      for_idx = i;
      break;
    }
  }
  ASSERT_GT(for_idx, -1);
  // Pas de FinPour -> jump_false non défini (-1)
  ASSERT_EQ_INT(app.stmts[for_idx].jump_false, -1);
}

/**
 * @brief Vérifie le parsing d'un Repeter sans Jusqu'a (bloc non fermé)
 * @details Teste qu'aucun statement UNTIL n'est créé
 */
static void test_parse_repeat_without_until(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nRepeter\n  x <- x + 1\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int repeat_idx = -1;
  int until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_REPEAT)
      repeat_idx = i;
    else if (app.stmts[i].type == ST_UNTIL)
      until_idx = i;
  }
  ASSERT_GT(repeat_idx, -1);
  // Pas de Jusqu'a -> pas de statement UNTIL
  ASSERT_EQ_INT(until_idx, -1);
}

/**
 * @brief Vérifie le parsing d'un Sinon orphelin (sans Si)
 * @details Teste que le parser ne crashe pas et que Sinon est classé ST_ELSE
 */
static void test_parse_orphan_else(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSinon\n  x <- 1\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int else_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ELSE)
    {
      else_idx = i;
      break;
    }
  }
  ASSERT_GT(else_idx, -1);
}

/**
 * @brief Vérifie le parsing d'un FinSi orphelin (sans Si)
 * @details Teste que le parser ne crashe pas et que FinSi est classé ST_ENDIF
 */
static void test_parse_orphan_endif(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nFinSi\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int endif_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDIF)
    {
      endif_idx = i;
      break;
    }
  }
  ASSERT_GT(endif_idx, -1);
}

/**
 * @brief Vérifie le parsing d'un FinTantQue orphelin (sans TantQue)
 * @details Teste que le parser ne crashe pas et que FinTantQue est classé ST_ENDWHILE
 */
static void test_parse_orphan_endwhile(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nFinTantQue\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int endwhile_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDWHILE)
    {
      endwhile_idx = i;
      break;
    }
  }
  ASSERT_GT(endwhile_idx, -1);
}

/**
 * @brief Vérifie le parsing d'un FinPour orphelin (sans Pour)
 * @details Teste que le parser ne crashe pas et que FinPour est classé ST_ENDFOR
 */
static void test_parse_orphan_endfor(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nFinPour\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int endfor_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_ENDFOR)
    {
      endfor_idx = i;
      break;
    }
  }
  ASSERT_GT(endfor_idx, -1);
}

/**
 * @brief Vérifie le parsing d'un Jusqu'a orphelin (sans Repeter)
 * @details Teste que le parser ne crashe pas et que jump/repeat_idx restent à -1
 */
static void test_parse_orphan_until(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nJusqu'a x > 5\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  int until_idx = -1;
  for (int i = 0; i < app.nstmts; i++)
  {
    if (app.stmts[i].type == ST_UNTIL)
    {
      until_idx = i;
      break;
    }
  }
  ASSERT_GT(until_idx, -1);
  ASSERT_EQ_INT(app.stmts[until_idx].jump, -1);
  ASSERT_EQ_INT(app.stmts[until_idx].repeat_idx, -1);
}

/**
 * @brief Vérifie le diagnostic d'un FinTantQue orphelin au parsing
 * @details Teste que l'appariement signale l'erreur (error_count) et laisse
 *          le jump à -1 pour que la VM ne saute pas hors tableau
 */
static void test_parse_orphan_endwhile_reports_error(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"hi\"\nFinTantQue\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie le diagnostic d'un bloc non fermé au parsing
 * @details Teste que "Si" sans "FinSi" est signalé à la fin du parsing
 */
static void test_parse_unclosed_if_reports_error(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nSi x > 0 Alors\n  y <- 1\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie le diagnostic de blocs croisés au parsing
 * @details Teste que "Si … TantQue … FinSi … FinTantQue" est signalé :
 *          le FinSi ne correspond pas au TantQue ouvert en dernier
 */
static void test_parse_crossed_blocks_reports_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 1\nSi x > 0 "
                    "Alors\n  TantQue x > 0 Faire\n    x <- x - 1\n  FinSi\nFinTantQue\nEnd\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie le diagnostic de dépassement de MAX_STMTS
 * @details Teste qu'un programme de plus de 2000 instructions est tronqué
 * à MAX_STMTS avec une erreur comptée (régression : reste du programme
 * ignoré silencieusement)
 */
static void test_parse_too_many_statements_reports_error(void)
{
  // Given
  static char src[16384];
  int pos = 0;
  const char* header = "Algorithm Test\nDebut\n";
  strcpy(src + pos, header);
  pos += (int) strlen(header);
  for (int line_idx = 0; line_idx < 2100; line_idx++)
  {
    strcpy(src + pos, "x <- 1\n");
    pos += 7;
  }
  strcpy(src + pos, "Fin\n");

  // When
  parse_program(&app, src);

  // Then
  ASSERT_EQ_INT(app.nstmts, MAX_STMTS);
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie qu'un programme sans Fin/End final est rejeté au parsing
 * @details Teste que l'absence du statement final Fin (ou End) incrémente
 * error_count, afin qu'une boucle Pour terminée ne retombe pas dans son
 * corps jusqu'au budget d'étapes
 */
static void test_parse_missing_final_fin_reports_error(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 a 3\n  x <- i\nFinPour\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie qu'un programme avec Fin final ne produit aucune erreur
 * @details Teste que la présence du statement final Fin (variante FR)
 * laisse error_count à zéro
 */
static void test_parse_final_fin_no_error(void)
{
  // Given
  const char* src =
      "Algorithme Test\nVariable i : entier\nDebut\nPour i de 1 a 3\n  x <- i\nFinPour\nFin\n";

  // When
  parse_program(&app, src);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
}

TEST_SUITE(parser_tests)
{
  TEST_CASE(test_classify_decl);
  TEST_CASE(test_classify_assign_arrow);
  TEST_CASE(test_classify_assign_equal);
  TEST_CASE(test_classify_if);
  TEST_CASE(test_classify_if_with_equality);
  TEST_CASE(test_classify_while_with_equality);
  TEST_CASE(test_classify_until_with_equality);
  TEST_CASE(test_classify_print_with_equals_in_string);
  TEST_CASE(test_classify_repeat_english);
  TEST_CASE(test_classify_until_english);
  TEST_CASE(test_classify_read_english);
  TEST_CASE(test_classify_else);
  TEST_CASE(test_classify_endif);
  TEST_CASE(test_classify_while);
  TEST_CASE(test_classify_endwhile);
  TEST_CASE(test_classify_for);
  TEST_CASE(test_classify_endfor);
  TEST_CASE(test_classify_repeat);
  TEST_CASE(test_classify_until);
  TEST_CASE(test_classify_print);
  TEST_CASE(test_classify_input);
  TEST_CASE(test_classify_unknown);
  TEST_CASE(test_parse_decl_multiple);
  TEST_CASE(test_parse_for_with_step);
  TEST_CASE(test_parse_if_else_block);
  TEST_CASE(test_parse_while_block);
  TEST_CASE(test_parse_for_block);
  TEST_CASE(test_parse_repeat_until_block);
  TEST_CASE(test_parse_if_without_endif);
  TEST_CASE(test_parse_while_without_endwhile);
  TEST_CASE(test_parse_empty_line_ignored);
  TEST_CASE(test_parse_for_without_endfor);
  TEST_CASE(test_parse_repeat_without_until);
  TEST_CASE(test_parse_orphan_else);
  TEST_CASE(test_parse_orphan_endif);
  TEST_CASE(test_parse_orphan_endwhile);
  TEST_CASE(test_parse_orphan_endfor);
  TEST_CASE(test_parse_orphan_until);
  TEST_CASE(test_parse_orphan_endwhile_reports_error);
  TEST_CASE(test_parse_unclosed_if_reports_error);
  TEST_CASE(test_parse_crossed_blocks_reports_error);
  TEST_CASE(test_parse_too_many_statements_reports_error);
  TEST_CASE(test_parse_missing_final_fin_reports_error);
  TEST_CASE(test_parse_final_fin_no_error);
}