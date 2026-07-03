#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/structures.h"

static int passed = 0;
static int failed = 0;

#define CHECK(cond, msg) \
    do { \
        if (cond) { printf("  [OK] %s\n", msg); passed++; } \
        else      { printf("  [FAIL] %s\n", msg); failed++; } \
    } while(0)

void test_dlist_lpush_rpush(void) {
    printf("\n-- dlist lpush / rpush --\n");
    DList *l = dlist_create();
    dlist_rpush(l, "b");
    dlist_lpush(l, "a");
    dlist_rpush(l, "c");
    CHECK(l->size == 3,                     "size == 3");
    CHECK(strcmp(l->head->value, "a") == 0, "head == a");
    CHECK(strcmp(l->tail->value, "c") == 0, "tail == c");
    dlist_free(l);
}

void test_dlist_lpop(void) {
    printf("\n-- dlist lpop --\n");
    DList *l = dlist_create();
    dlist_rpush(l, "x");
    dlist_rpush(l, "y");
    char *v = dlist_lpop(l);
    CHECK(strcmp(v, "x") == 0, "lpop retourne x"); free(v);
    CHECK(l->size == 1,        "size == 1 apres lpop");
    v = dlist_lpop(l);
    CHECK(strcmp(v, "y") == 0, "lpop retourne y"); free(v);
    CHECK(l->size == 0,        "size == 0 liste vide");
    CHECK(dlist_lpop(l) == NULL, "lpop liste vide retourne NULL");
    dlist_free(l);
}

void test_dlist_rpop(void) {
    printf("\n-- dlist rpop --\n");
    DList *l = dlist_create();
    dlist_rpush(l, "1"); dlist_rpush(l, "2"); dlist_rpush(l, "3");
    char *v = dlist_rpop(l);
    CHECK(strcmp(v, "3") == 0, "rpop retourne 3"); free(v);
    v = dlist_rpop(l);
    CHECK(strcmp(v, "2") == 0, "rpop retourne 2"); free(v);
    CHECK(l->size == 1, "size == 1");
    dlist_free(l);
}

void test_node_string(void) {
    printf("\n-- node string --\n");
    Node *n = node_create_string("username", "alice");
    CHECK(strcmp(n->key, "username") == 0,   "key == username");
    CHECK(n->type == TYPE_STRING,             "type == TYPE_STRING");
    CHECK(strcmp(n->value.str, "alice") == 0, "value == alice");
    CHECK(n->next == NULL,                    "next == NULL");
    node_free(n);
    printf("  [OK] node libere sans erreur\n"); passed++;
}

void test_node_list(void) {
    printf("\n-- node list --\n");
    Node *n = node_create_list("mylist");
    CHECK(strcmp(n->key, "mylist") == 0, "key == mylist");
    CHECK(n->type == TYPE_LIST,          "type == TYPE_LIST");
    CHECK(n->value.list != NULL,         "DList allouee");
    CHECK(n->value.list->size == 0,      "DList initialement vide");
    dlist_rpush(n->value.list, "hello");
    CHECK(n->value.list->size == 1, "DList size == 1 apres rpush");
    node_free(n);
    printf("  [OK] node list libere sans erreur\n"); passed++;
}

int main(void) {
    printf("========================================\n");
    printf("  alpha-Redis - Tests Etape 1            \n");
    printf("========================================\n");
    test_dlist_lpush_rpush();
    test_dlist_lpop();
    test_dlist_rpop();
    test_node_string();
    test_node_list();
    printf("\n========================================\n");
    printf("  Resultat : %d passes, %d echoues\n", passed, failed);
    printf("========================================\n");
    return failed > 0 ? 1 : 0;
}
