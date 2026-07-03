#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/hashtable.h"

/* ============================================================
 *  Fonction de hachage DJB2
 *  Complexité : O(n) sur la longueur de la clé — traité comme O(1)
 *  car les clés sont courtes et bornées en pratique.
 * ============================================================ */
unsigned long djb2(const char *key) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*key++))
        hash = ((hash << 5) + hash) + c;   /* hash * 33 + c */
    return hash;
}

/* Index dans le tableau à partir d'une clé */
static int bucket_index(const char *key) {
    return (int)(djb2(key) % HT_CAPACITY);
}

/* ============================================================
 *  Cycle de vie
 * ============================================================ */
HashTable *ht_create(void) {
    HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
    if (!ht) { perror("malloc"); exit(EXIT_FAILURE); }
    ht->buckets = (Node **)calloc(HT_CAPACITY, sizeof(Node *));
    if (!ht->buckets) { perror("calloc"); exit(EXIT_FAILURE); }
    ht->size = 0;
    return ht;
}

void ht_free(HashTable *ht) {
    if (!ht) return;
    for (int i = 0; i < HT_CAPACITY; i++) {
        Node *curr = ht->buckets[i];
        while (curr) {
            Node *next = curr->next;
            node_free(curr);
            curr = next;
        }
    }
    free(ht->buckets);
    free(ht);
}

/* ============================================================
 *  Recherche interne d'un nœud par clé dans un bucket
 * ============================================================ */
Node *ht_get_node(HashTable *ht, const char *key) {
    int   idx  = bucket_index(key);
    Node *curr = ht->buckets[idx];
    while (curr) {
        if (strcmp(curr->key, key) == 0)
            return curr;
        curr = curr->next;
    }
    return NULL;
}

/* ============================================================
 *  Opérations STRING
 * ============================================================ */

/* SET key value — insère ou met à jour */
void ht_set(HashTable *ht, const char *key, const char *value) {
    Node *existing = ht_get_node(ht, key);

    if (existing) {
        /* Clé déjà présente : on met à jour la valeur */
        if (existing->type == TYPE_LIST) {
            /* écrase une liste par une string */
            dlist_free(existing->value.list);
            existing->value.list = NULL;
        } else {
            free(existing->value.str);
        }
        existing->type      = TYPE_STRING;
        existing->value.str = strdup(value);
        return;
    }

    /* Nouvelle clé : insertion en tête du bucket */
    int   idx  = bucket_index(key);
    Node *node = node_create_string(key, value);
    node->next        = ht->buckets[idx];
    ht->buckets[idx]  = node;
    ht->size++;
}

/* GET key — retourne la valeur (pointeur interne, ne pas libérer) */
char *ht_get(HashTable *ht, const char *key) {
    Node *node = ht_get_node(ht, key);
    if (!node || node->type != TYPE_STRING)
        return NULL;
    return node->value.str;
}

/* DEL key — supprime la clé, retourne 1 si trouvée, 0 sinon */
int ht_del(HashTable *ht, const char *key) {
    int   idx  = bucket_index(key);
    Node *curr = ht->buckets[idx];
    Node *prev = NULL;

    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            if (prev)
                prev->next = curr->next;
            else
                ht->buckets[idx] = curr->next;
            node_free(curr);
            ht->size--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

/* ============================================================
 *  Opérations LIST
 * ============================================================ */

/* Retourne (ou crée) le nœud de type LIST pour une clé */
static Node *get_or_create_list_node(HashTable *ht, const char *key) {
    Node *node = ht_get_node(ht, key);

    if (node) {
        /* La clé existe mais c'est une string : erreur de type */
        if (node->type != TYPE_LIST)
            return NULL;
        return node;
    }

    /* Création d'un nouveau nœud liste */
    int idx       = bucket_index(key);
    node          = node_create_list(key);
    node->next    = ht->buckets[idx];
    ht->buckets[idx] = node;
    ht->size++;
    return node;
}

int ht_lpush(HashTable *ht, const char *key, const char *value) {
    Node *node = get_or_create_list_node(ht, key);
    if (!node) return 0;   /* erreur de type */
    dlist_lpush(node->value.list, value);
    return 1;
}

int ht_rpush(HashTable *ht, const char *key, const char *value) {
    Node *node = get_or_create_list_node(ht, key);
    if (!node) return 0;
    dlist_rpush(node->value.list, value);
    return 1;
}

char *ht_lpop(HashTable *ht, const char *key) {
    Node *node = ht_get_node(ht, key);
    if (!node || node->type != TYPE_LIST) return NULL;
    return dlist_lpop(node->value.list);
}

char *ht_rpop(HashTable *ht, const char *key) {
    Node *node = ht_get_node(ht, key);
    if (!node || node->type != TYPE_LIST) return NULL;
    return dlist_rpop(node->value.list);
}
