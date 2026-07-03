#ifndef STRUCTURES_H
#define STRUCTURES_H

/* ============================================================
 *  alpha_redis — Structures de données de base
 *  Étape 1 : Nœuds de liste chaînée simple et doublement chaînée
 * ============================================================ */

/* ----------------------------------------------------------
 *  TYPE identifiant la nature de la valeur stockée
 * ---------------------------------------------------------- */
typedef enum {
    TYPE_STRING = 0,
    TYPE_LIST   = 1
} ValueType;

/* ----------------------------------------------------------
 *  Liste doublement chaînée  (type LIST de Redis)
 *  Utilisée pour LPUSH / RPUSH / LPOP / RPOP
 * ---------------------------------------------------------- */

typedef struct DNode {
    char        *value;
    struct DNode *prev;
    struct DNode *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    int    size;
} DList;

/* ----------------------------------------------------------
 *  Nœud de la liste chaînée simple
 *  Utilisée dans chaque bucket pour la gestion des collisions
 *  La valeur est soit une chaîne (char*) soit une DList*
 * ---------------------------------------------------------- */
typedef struct Node {
    char       *key;
    ValueType   type;
    union {
        char  *str;     /* TYPE_STRING */
        DList *list;    /* TYPE_LIST   */
    } value;
    struct Node *next;  /* prochain nœud dans le même bucket */
} Node;

/* ----------------------------------------------------------
 *  Fonctions — Liste doublement chaînée
 * ---------------------------------------------------------- */
DList *dlist_create(void);
void   dlist_lpush(DList *list, const char *value);
void   dlist_rpush(DList *list, const char *value);
char  *dlist_lpop(DList *list);   /* retourne une copie, appelant libère */
char  *dlist_rpop(DList *list);   /* retourne une copie, appelant libère */
void   dlist_free(DList *list);

/* ----------------------------------------------------------
 *  Fonctions — Nœud de liste chaînée simple
 * ---------------------------------------------------------- */
Node  *node_create_string(const char *key, const char *value);
Node  *node_create_list(const char *key);
void   node_free(Node *node);

#endif /* STRUCTURES_H */
