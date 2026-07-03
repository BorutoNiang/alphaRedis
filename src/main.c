#include <stdio.h>
#include "../include/hashtable.h"
#include "../include/interpreter.h"

int main(void) {
    printf("========================================\n");
    printf("  alpha-Redis  -  moteur NoSQL in-memory\n");
    printf("  Commandes : SET GET DEL LPUSH RPUSH   \n");
    printf("              LPOP RPOP EXIT             \n");
    printf("========================================\n");

    HashTable *ht = ht_create();
    interpreter_run(ht);
    ht_free(ht);
    return 0;
}
