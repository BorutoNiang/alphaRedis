#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/hashtable.h"

static int passed = 0;
static int failed = 0;

#define CHECK(cond, msg) \
    do { \
        if (cond) { printf("  [OK] %s\n", msg); passed++; } \
        else      { printf("  [FAIL] %s\n", msg); failed++; } \
    } while(0)

void test_djb2(void) {
    printf("\n-- djb2 --\n");
    CHECK(djb2("hello") == djb2("hello"), "deterministe");
    CHECK(djb2("foo") != djb2("bar"),     "foo != bar");
    CHECK(djb2("key") % HT_CAPACITY < HT_CAPACITY, "index dans [0, CAPACITY[");
}

void test_set_get(void) {
    printf("\n-- SET / GET --\n");
    HashTable *ht = ht_create();
    ht_set(ht, "name", "alice");
    CHECK(strcmp(ht_get(ht, "name"), "alice") == 0, "GET name == alice");
    CHECK(ht->size == 1, "size == 1");
    ht_set(ht, "name", "bob");
    CHECK(strcmp(ht_get(ht, "name"), "bob") == 0, "SET ecrase : GET name == bob");
    CHECK(ht->size == 1, "size toujours 1 apres update");
    CHECK(ht_get(ht, "unknown") == NULL, "GET cle absente == NULL");
    ht_free(ht);
}

void test_del(void) {
    printf("\n-- DEL --\n");
    HashTable *ht = ht_create();
    ht_set(ht, "x", "42");
    CHECK(ht_del(ht, "x") == 1,       "DEL existant retourne 1");
    CHECK(ht_get(ht, "x") == NULL,     "GET apres DEL == NULL");
    CHECK(ht->size == 0,               "size == 0 apres DEL");
    CHECK(ht_del(ht, "x") == 0,        "DEL absent retourne 0");
    ht_free(ht);
}

void test_collisions(void) {
    printf("\n-- collisions --\n");
    HashTable *ht = ht_create();
    char key[32], val[32];
    for (int i = 0; i < 2000; i++) {
        sprintf(key, "key_%d", i); sprintf(val, "val_%d", i);
        ht_set(ht, key, val);
    }
    CHECK(ht->size == 2000, "2000 cles inserees");
    int ok = 1;
    for (int i = 0; i < 2000; i++) {
        sprintf(key, "key_%d", i); sprintf(val, "val_%d", i);
        char *got = ht_get(ht, key);
        if (!got || strcmp(got, val) != 0) { ok = 0; break; }
    }
    CHECK(ok, "toutes les valeurs recuperees correctement");
    ht_free(ht);
}

void test_list_ops(void) {
    printf("\n-- LIST ops --\n");
    HashTable *ht = ht_create();
    ht_rpush(ht, "mylist", "a");
    ht_rpush(ht, "mylist", "b");
    ht_lpush(ht, "mylist", "z");
    char *v = ht_lpop(ht, "mylist");
    CHECK(strcmp(v, "z") == 0, "lpop retourne z"); free(v);
    v = ht_rpop(ht, "mylist");
    CHECK(strcmp(v, "b") == 0, "rpop retourne b"); free(v);
    v = ht_lpop(ht, "mylist");
    CHECK(strcmp(v, "a") == 0, "lpop retourne a"); free(v);
    CHECK(ht_lpop(ht, "mylist") == NULL, "lpop liste vide == NULL");
    CHECK(ht_lpop(ht, "ghost") == NULL,  "lpop cle absente == NULL");
    ht_free(ht);
}

void test_type_error(void) {
    printf("\n-- erreur de type --\n");
    HashTable *ht = ht_create();
    ht_set(ht, "k", "string_value");
    CHECK(ht_lpush(ht, "k", "x") == 0, "lpush sur STRING retourne 0");
    CHECK(strcmp(ht_get(ht, "k"), "string_value") == 0, "string inchangee");
    ht_free(ht);
}

int main(void) {
    printf("========================================\n");
    printf("  alpha-Redis - Tests Etape 2            \n");
    printf("========================================\n");
    test_djb2();
    test_set_get();
    test_del();
    test_collisions();
    test_list_ops();
    test_type_error();
    printf("\n========================================\n");
    printf("  Resultat : %d passes, %d echoues\n", passed, failed);
    printf("========================================\n");
    return failed > 0 ? 1 : 0;
}
