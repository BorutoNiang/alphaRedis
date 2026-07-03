#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/hashtable.h"
#include "../include/interpreter.h"

/*
 * Test de stress memoire - Etape 4
 * Verifie : pas de crash, comportement correct sur cas limites,
 * cycles insert/delete/reinsert, liberation complete.
 */

static int passed = 0;
static int failed = 0;

#define CHECK(cond, msg) \
    do { \
        if (cond) { printf("  [OK] %s\n", msg); passed++; } \
        else      { printf("  [FAIL] %s\n", msg); failed++; } \
    } while(0)

/* --- Cycle insert / delete / reinsert -------------------- */
void test_cycle_insert_delete(void) {
    printf("\n-- cycle insert/delete/reinsert (10000 iterations) --\n");
    HashTable *ht = ht_create();
    char key[32], val[32];

    for (int i = 0; i < 10000; i++) {
        sprintf(key, "k%d", i);
        sprintf(val, "v%d", i);
        ht_set(ht, key, val);
    }
    CHECK(ht->size == 10000, "10000 cles inserees");

    for (int i = 0; i < 10000; i++) {
        sprintf(key, "k%d", i);
        ht_del(ht, key);
    }
    CHECK(ht->size == 0, "toutes les cles supprimees");

    /* reinsertion apres suppression */
    for (int i = 0; i < 500; i++) {
        sprintf(key, "k%d", i);
        sprintf(val, "v%d_new", i);
        ht_set(ht, key, val);
    }
    int ok = 1;
    for (int i = 0; i < 500; i++) {
        sprintf(key, "k%d", i);
        sprintf(val, "v%d_new", i);
        char *got = ht_get(ht, key);
        if (!got || strcmp(got, val) != 0) { ok = 0; break; }
    }
    CHECK(ok, "reinsertion correcte apres suppression");

    ht_free(ht);
}

/* --- SET ecrase une LIST par une STRING ------------------ */
void test_overwrite_list_with_string(void) {
    printf("\n-- SET ecrase une LIST par une STRING --\n");
    HashTable *ht = ht_create();

    ht_rpush(ht, "key", "a");
    ht_rpush(ht, "key", "b");

    /* SET doit ecraser la liste sans fuite */
    ht_set(ht, "key", "string_value");
    char *v = ht_get(ht, "key");
    CHECK(v && strcmp(v, "string_value") == 0, "valeur string apres ecrasement de liste");
    CHECK(ht->size == 1, "size reste 1");

    ht_free(ht);
}

/* --- Listes longues (push/pop en boucle) ----------------- */
void test_long_list(void) {
    printf("\n-- liste longue (5000 rpush + 5000 rpop) --\n");
    HashTable *ht = ht_create();
    char val[32];

    for (int i = 0; i < 5000; i++) {
        sprintf(val, "item%d", i);
        ht_rpush(ht, "mylist", val);
    }

    Node *n = ht_get_node(ht, "mylist");
    CHECK(n && n->value.list->size == 5000, "5000 elements dans la liste");

    int ok = 1;
    for (int i = 4999; i >= 0; i--) {
        char *got = ht_rpop(ht, "mylist");
        sprintf(val, "item%d", i);
        if (!got || strcmp(got, val) != 0) { ok = 0; free(got); break; }
        free(got);
    }
    CHECK(ok, "rpop retourne les elements dans le bon ordre");

    n = ht_get_node(ht, "mylist");
    CHECK(n && n->value.list->size == 0, "liste vide apres tout rpop");

    ht_free(ht);
}

/* --- Cles avec meme prefixe (risque collision) ----------- */
void test_similar_keys(void) {
    printf("\n-- cles similaires (risque collision) --\n");
    HashTable *ht = ht_create();

    ht_set(ht, "user:1:name",  "alice");
    ht_set(ht, "user:1:email", "alice@example.com");
    ht_set(ht, "user:2:name",  "bob");
    ht_set(ht, "user:2:email", "bob@example.com");

    CHECK(strcmp(ht_get(ht, "user:1:name"),  "alice") == 0,             "user:1:name");
    CHECK(strcmp(ht_get(ht, "user:1:email"), "alice@example.com") == 0, "user:1:email");
    CHECK(strcmp(ht_get(ht, "user:2:name"),  "bob") == 0,               "user:2:name");
    CHECK(strcmp(ht_get(ht, "user:2:email"), "bob@example.com") == 0,   "user:2:email");

    ht_free(ht);
}

/* --- Interpreter : session complete simulee -------------- */
void test_full_session(void) {
    printf("\n-- session complete via interpreter --\n");
    HashTable *ht = ht_create();
    FILE *tmp;
    char buf[256];

    const char *cmds[] = {
        "SET name alice",
        "SET age 30",
        "RPUSH tasks eat",
        "RPUSH tasks code",
        "RPUSH tasks sleep",
        "GET name",
        "GET age",
        "LPOP tasks",
        "RPOP tasks",
        "DEL age",
        "GET age",
        NULL
    };
    const char *expected[] = {
        "OK", "OK",
        "(integer) 1", "(integer) 2", "(integer) 3",
        "\"alice\"", "\"30\"",
        "\"eat\"", "\"sleep\"",
        "(integer) 1", "(nil)"
    };

    int ok = 1;
    for (int i = 0; cmds[i]; i++) {
        tmp = tmpfile();
        interpreter_exec(ht, cmds[i], tmp);
        fflush(tmp); rewind(tmp);
        size_t n = fread(buf, 1, sizeof(buf)-1, tmp);
        buf[n] = '\0';
        fclose(tmp);
        if (n > 0 && buf[n-1] == '\n') buf[n-1] = '\0';
        if (strcmp(buf, expected[i]) != 0) {
            printf("    cmd='%s' got='%s' expected='%s'\n", cmds[i], buf, expected[i]);
            ok = 0;
        }
    }
    CHECK(ok, "toutes les commandes de la session sont correctes");

    ht_free(ht);
}

int main(void) {
    printf("==========================================\n");
    printf("  alpha-Redis -- Tests Etape 4 : Memoire  \n");
    printf("==========================================\n");

    test_cycle_insert_delete();
    test_overwrite_list_with_string();
    test_long_list();
    test_similar_keys();
    test_full_session();

    printf("\n==========================================\n");
    printf("  Resultat : %d passes, %d echoues\n", passed, failed);
    printf("==========================================\n");
    return failed > 0 ? 1 : 0;
}
