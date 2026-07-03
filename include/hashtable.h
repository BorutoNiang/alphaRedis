#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "structures.h"

/* ============================================================
 *  α-Redis — Table de hachage
 *  Étape 2 : indexation par DJB2 + chaînage séparé
 * ============================================================ */

#define HT_CAPACITY 1024   /* nombre de buckets (puissance de 2) */

typedef struct {
    Node **buckets;   /* tableau de HT_CAPACITY pointeurs vers Node */
    int    size;      /* nombre de clés stockées */
} HashTable;

/* Cycle de vie */
HashTable *ht_create(void);
void       ht_free(HashTable *ht);

/* Fonction de hachage */
unsigned long djb2(const char *key);

/* Opérations STRING — O(1) */
void  ht_set(HashTable *ht, const char *key, const char *value);
char *ht_get(HashTable *ht, const char *key);   /* NULL si absent */
int   ht_del(HashTable *ht, const char *key);   /* 1 = supprimé, 0 = absent */

/* Accès interne au nœud (utile pour les commandes LIST) */
Node *ht_get_node(HashTable *ht, const char *key);

/* Opérations LIST — O(1) aux extrémités */
int   ht_lpush(HashTable *ht, const char *key, const char *value);
int   ht_rpush(HashTable *ht, const char *key, const char *value);
char *ht_lpop(HashTable *ht, const char *key);  /* NULL si absent/vide */
char *ht_rpop(HashTable *ht, const char *key);  /* NULL si absent/vide */

#endif /* HASHTABLE_H */
