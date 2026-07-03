# alpha-Redis

Moteur de stockage NoSQL cle-valeur in-memory, inspire de Redis, developpe en C from scratch.

## Compilation

```bash
gcc -Wall -Wextra -g -o alpha_redis.exe src/main.c src/structures.c src/hashtable.c src/interpreter.c
```

## Lancement

```bash
.\alpha_redis.exe
```

## Commandes disponibles

| Commande | Description |
|----------|-------------|
| `SET key value` | Stocke une valeur |
| `GET key` | Recupere une valeur |
| `DEL key` | Supprime une cle |
| `LPUSH key value` | Insere en tete de liste |
| `RPUSH key value` | Insere en queue de liste |
| `LPOP key` | Extrait la tete de liste |
| `RPOP key` | Extrait la queue de liste |
| `EXIT` | Quitte le programme |

## Tests

```bash
gcc -Wall -Wextra -g -o test_structures.exe tests/test_structures.c src/structures.c
gcc -Wall -Wextra -g -o test_hashtable.exe  tests/test_hashtable.c  src/structures.c src/hashtable.c
gcc -Wall -Wextra -g -o test_interpreter.exe tests/test_interpreter.c src/structures.c src/hashtable.c src/interpreter.c
gcc -Wall -Wextra -g -o test_memory.exe     tests/test_memory.c     src/structures.c src/hashtable.c src/interpreter.c
```
