#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/interpreter.h"

/* ============================================================
 *  Utilitaires internes
 * ============================================================ */

/* Convertit une chaîne en majuscules en place */
static void to_upper(char *s) {
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

/* Découpe `line` en tokens séparés par des espaces.
 * Retourne le nombre de tokens trouvés (max MAX_ARGS).
 * Les pointeurs dans `args` pointent dans la copie `buf`. */
static int tokenize(const char *line, char *buf, char *args[], int max_args) {
    strncpy(buf, line, MAX_LINE - 1);
    buf[MAX_LINE - 1] = '\0';

    int count = 0;
    char *p = buf;

    while (*p && count < max_args) {
        /* saute les espaces */
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;

        args[count++] = p;

        /* avance jusqu'au prochain espace */
        while (*p && !isspace((unsigned char)*p)) p++;
        if (*p) *p++ = '\0';
    }
    return count;
}

/* ============================================================
 *  Dispatch des commandes
 * ============================================================ */
int interpreter_exec(HashTable *ht, const char *line, FILE *out) {

    /* ignore les lignes vides et les commentaires */
    if (!line || !*line || *line == '#') return 0;

    char  buf[MAX_LINE];
    char *args[MAX_ARGS];
    int   argc = tokenize(line, buf, args, MAX_ARGS);
    if (argc == 0) return 0;

    /* La commande est le premier token, en majuscules */
    to_upper(args[0]);
    const char *cmd = args[0];

    /* ---- EXIT / QUIT ------------------------------------ */
    if (strcmp(cmd, "EXIT") == 0 || strcmp(cmd, "QUIT") == 0) {
        fprintf(out, "Bye.\n");
        return -1;
    }

    /* ---- SET key value ---------------------------------- */
    if (strcmp(cmd, "SET") == 0) {
        if (argc < 3) { fprintf(out, "(error) Usage: SET key value\n"); return 0; }
        ht_set(ht, args[1], args[2]);
        fprintf(out, "OK\n");
        return 0;
    }

    /* ---- GET key --------------------------------------- */
    if (strcmp(cmd, "GET") == 0) {
        if (argc < 2) { fprintf(out, "(error) Usage: GET key\n"); return 0; }
        char *val = ht_get(ht, args[1]);
        if (val)  fprintf(out, "\"%s\"\n", val);
        else      fprintf(out, "(nil)\n");
        return 0;
    }

    /* ---- DEL key --------------------------------------- */
    if (strcmp(cmd, "DEL") == 0) {
        if (argc < 2) { fprintf(out, "(error) Usage: DEL key\n"); return 0; }
        int deleted = ht_del(ht, args[1]);
        fprintf(out, "(integer) %d\n", deleted);
        return 0;
    }

    /* ---- LPUSH key value ------------------------------- */
    if (strcmp(cmd, "LPUSH") == 0) {
        if (argc < 3) { fprintf(out, "(error) Usage: LPUSH key value\n"); return 0; }
        if (!ht_lpush(ht, args[1], args[2]))
            fprintf(out, "(error) WRONGTYPE key holds a string, not a list\n");
        else {
            Node *n = ht_get_node(ht, args[1]);
            fprintf(out, "(integer) %d\n", n->value.list->size);
        }
        return 0;
    }

    /* ---- RPUSH key value ------------------------------- */
    if (strcmp(cmd, "RPUSH") == 0) {
        if (argc < 3) { fprintf(out, "(error) Usage: RPUSH key value\n"); return 0; }
        if (!ht_rpush(ht, args[1], args[2]))
            fprintf(out, "(error) WRONGTYPE key holds a string, not a list\n");
        else {
            Node *n = ht_get_node(ht, args[1]);
            fprintf(out, "(integer) %d\n", n->value.list->size);
        }
        return 0;
    }

    /* ---- LPOP key -------------------------------------- */
    if (strcmp(cmd, "LPOP") == 0) {
        if (argc < 2) { fprintf(out, "(error) Usage: LPOP key\n"); return 0; }
        char *val = ht_lpop(ht, args[1]);
        if (val) { fprintf(out, "\"%s\"\n", val); free(val); }
        else       fprintf(out, "(nil)\n");
        return 0;
    }

    /* ---- RPOP key -------------------------------------- */
    if (strcmp(cmd, "RPOP") == 0) {
        if (argc < 2) { fprintf(out, "(error) Usage: RPOP key\n"); return 0; }
        char *val = ht_rpop(ht, args[1]);
        if (val) { fprintf(out, "\"%s\"\n", val); free(val); }
        else       fprintf(out, "(nil)\n");
        return 0;
    }

    /* ---- commande inconnue ----------------------------- */
    fprintf(out, "(error) unknown command '%s'\n", cmd);
    return 0;
}

/* ============================================================
 *  Boucle REPL
 * ============================================================ */
void interpreter_run(HashTable *ht) {
    char line[MAX_LINE];
    printf("alpha-redis> ");
    fflush(stdout);

    while (fgets(line, sizeof(line), stdin)) {
        /* retire \n et \r (Windows CRLF) */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';
        if (len > 0 && line[len - 1] == '\r') line[--len] = '\0';

        if (interpreter_exec(ht, line, stdout) == -1)
            break;

        printf("alpha-redis> ");
        fflush(stdout);
    }
}
