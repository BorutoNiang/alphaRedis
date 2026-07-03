#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "hashtable.h"

/* ============================================================
 *  α-Redis — Interpréteur de commandes
 *  Étape 3 : parsing + dispatch des commandes textuelles
 * ============================================================ */

#define MAX_LINE  1024
#define MAX_ARGS  4

/* Exécute une ligne de commande sur la hash table.
 * Écrit la réponse dans `out` (passer stdout pour usage normal).
 * Retourne 0 pour continuer, -1 pour quitter (commande EXIT). */
int interpreter_exec(HashTable *ht, const char *line, FILE *out);

/* Lance la boucle REPL interactive (lit stdin en continu). */
void interpreter_run(HashTable *ht);

#endif /* INTERPRETER_H */
