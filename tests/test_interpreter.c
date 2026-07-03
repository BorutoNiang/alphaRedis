#include <stdio.h>
#include <string.h>
#include "../include/hashtable.h"
#include "../include/interpreter.h"

static int passed = 0;
static int failed = 0;

static char cap[512];
static void run_cmd(HashTable *ht, const char *cmd) {
    FILE *tmp = tmpfile();
    interpreter_exec(ht, cmd, tmp);
    fflush(tmp);
    rewind(tmp);
    size_t n = fread(cap, 1, sizeof(cap) - 1, tmp);
    cap[n] = '\0';
    fclose(tmp);
    if (n > 0 && cap[n-1] == '\n') cap[n-1] = '\0';
}

#define TEST(ht, cmd, expected, msg) \
    do { \
        run_cmd(ht, cmd); \
        if (strcmp(cap, expected) == 0) { printf("  [OK] %s\n", msg); passed++; } \
        else { printf("  [FAIL] %s\n    got:      '%s'\n    expected: '%s'\n", msg, cap, expected); failed++; } \
    } while(0)

#define TEST_CONTAINS(ht, cmd, substr, msg) \
    do { \
        run_cmd(ht, cmd); \
        if (strstr(cap, substr)) { printf("  [OK] %s\n", msg); passed++; } \
        else { printf("  [FAIL] %s\n    got: '%s'\n    expected substring: '%s'\n", msg, cap, substr); failed++; } \
    } while(0)

void test_set_get(void) {
    printf("\n-- SET / GET --\n");
    HashTable *ht = ht_create();
    TEST(ht, "SET city Paris", "OK",       "SET retourne OK");
    TEST(ht, "GET city",       "\"Paris\"", "GET retourne la valeur");
    TEST(ht, "GET ghost",      "(nil)",     "GET absent retourne (nil)");
    TEST(ht, "SET city Lyon",  "OK",        "SET ecrase");
    TEST(ht, "GET city",       "\"Lyon\"",  "GET apres ecrasement");
    ht_free(ht);
}

void test_del(void) {
    printf("\n-- DEL --\n");
    HashTable *ht = ht_create();
    TEST(ht, "SET k v", "OK",          "SET");
    TEST(ht, "DEL k",   "(integer) 1", "DEL existant");
    TEST(ht, "GET k",   "(nil)",        "GET apres DEL");
    TEST(ht, "DEL k",   "(integer) 0", "DEL absent");
    ht_free(ht);
}

void test_list(void) {
    printf("\n-- LPUSH / RPUSH / LPOP / RPOP --\n");
    HashTable *ht = ht_create();
    TEST(ht, "RPUSH queue a", "(integer) 1", "RPUSH 1er element");
    TEST(ht, "RPUSH queue b", "(integer) 2", "RPUSH 2e element");
    TEST(ht, "LPUSH queue z", "(integer) 3", "LPUSH en tete");
    TEST(ht, "LPOP  queue",   "\"z\"",        "LPOP retourne z");
    TEST(ht, "RPOP  queue",   "\"b\"",        "RPOP retourne b");
    TEST(ht, "LPOP  queue",   "\"a\"",        "LPOP retourne a");
    TEST(ht, "LPOP  queue",   "(nil)",         "LPOP liste vide");
    ht_free(ht);
}

void test_type_error(void) {
    printf("\n-- erreur de type --\n");
    HashTable *ht = ht_create();
    TEST(ht, "SET k string", "OK", "SET string");
    TEST_CONTAINS(ht, "LPUSH k val", "WRONGTYPE", "LPUSH sur STRING => WRONGTYPE");
    ht_free(ht);
}

void test_bad_usage(void) {
    printf("\n-- mauvais usage --\n");
    HashTable *ht = ht_create();
    TEST_CONTAINS(ht, "SET onlykey", "error",           "SET sans value => error");
    TEST_CONTAINS(ht, "UNKNOWN cmd", "unknown command", "commande inconnue => error");
    TEST(ht, "EXIT", "Bye.", "EXIT retourne Bye.");
    ht_free(ht);
}

void test_case_insensitive(void) {
    printf("\n-- insensibilite a la casse --\n");
    HashTable *ht = ht_create();
    TEST(ht, "set foo bar", "OK",      "set minuscules");
    TEST(ht, "get foo",     "\"bar\"", "get minuscules");
    ht_free(ht);
}

int main(void) {
    printf("==========================================\n");
    printf("  alpha-Redis -- Tests Etape 3            \n");
    printf("==========================================\n");

    test_set_get();
    test_del();
    test_list();
    test_type_error();
    test_bad_usage();
    test_case_insensitive();

    printf("\n==========================================\n");
    printf("  Resultat : %d passes, %d echoues\n", passed, failed);
    printf("==========================================\n");
    return failed > 0 ? 1 : 0;
}
