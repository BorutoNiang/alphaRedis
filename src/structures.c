#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/structures.h"

/* ============================================================
 *  Utilitaire interne : duplication de chaîne (équivalent strdup)
 * ============================================================ */
static char *str_dup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char  *copy = (char *)malloc(len);
    if (!copy) { perror("malloc"); exit(EXIT_FAILURE); }
    memcpy(copy, s, len);
    return copy;
}

/* ============================================================
 *  Liste doublement chaînée
 * ============================================================ */

DList *dlist_create(void) {
    DList *list = (DList *)malloc(sizeof(DList));
    if (!list) { perror("malloc"); exit(EXIT_FAILURE); }
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    return list;
}

/* Insère en tête — O(1) */
void dlist_lpush(DList *list, const char *value) {
    DNode *node = (DNode *)malloc(sizeof(DNode));
    if (!node) { perror("malloc"); exit(EXIT_FAILURE); }
    node->value = str_dup(value);
    node->prev  = NULL;
    node->next  = list->head;

    if (list->head)
        list->head->prev = node;
    else
        list->tail = node;   /* liste était vide */

    list->head = node;
    list->size++;
}

/* Insère en queue — O(1) */
void dlist_rpush(DList *list, const char *value) {
    DNode *node = (DNode *)malloc(sizeof(DNode));
    if (!node) { perror("malloc"); exit(EXIT_FAILURE); }
    node->value = str_dup(value);
    node->next  = NULL;
    node->prev  = list->tail;

    if (list->tail)
        list->tail->next = node;
    else
        list->head = node;   /* liste était vide */

    list->tail = node;
    list->size++;
}

/* Extrait et retourne la valeur en tête — O(1) — NULL si vide */
char *dlist_lpop(DList *list) {
    if (!list->head) return NULL;

    DNode *node  = list->head;
    char  *value = node->value;   /* on transfère la propriété au appelant */

    list->head = node->next;
    if (list->head)
        list->head->prev = NULL;
    else
        list->tail = NULL;   /* liste maintenant vide */

    free(node);
    list->size--;
    return value;   /* l'appelant doit libérer */
}

/* Extrait et retourne la valeur en queue — O(1) — NULL si vide */
char *dlist_rpop(DList *list) {
    if (!list->tail) return NULL;

    DNode *node  = list->tail;
    char  *value = node->value;

    list->tail = node->prev;
    if (list->tail)
        list->tail->next = NULL;
    else
        list->head = NULL;

    free(node);
    list->size--;
    return value;
}

/* Libère tous les nœuds et la liste elle-même */
void dlist_free(DList *list) {
    if (!list) return;
    DNode *curr = list->head;
    while (curr) {
        DNode *next = curr->next;
        free(curr->value);
        free(curr);
        curr = next;
    }
    free(list);
}

/* ============================================================
 *  Nœud de liste chaînée simple (bucket de hash table)
 * ============================================================ */

Node *node_create_string(const char *key, const char *value) {
    Node *node = (Node *)malloc(sizeof(Node));
    if (!node) { perror("malloc"); exit(EXIT_FAILURE); }
    node->key        = str_dup(key);
    node->type       = TYPE_STRING;
    node->value.str  = str_dup(value);
    node->next       = NULL;
    return node;
}

Node *node_create_list(const char *key) {
    Node *node = (Node *)malloc(sizeof(Node));
    if (!node) { perror("malloc"); exit(EXIT_FAILURE); }
    node->key        = str_dup(key);
    node->type       = TYPE_LIST;
    node->value.list = dlist_create();
    node->next       = NULL;
    return node;
}

/* Libère le nœud et sa valeur (string ou DList) */
void node_free(Node *node) {
    if (!node) return;
    free(node->key);
    if (node->type == TYPE_STRING)
        free(node->value.str);
    else
        dlist_free(node->value.list);
    free(node);
}
