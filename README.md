# alpha-Redis

Un moteur de stockage NoSQL cle-valeur **in-memory**, inspire de Redis, developpe entierement en **C** sans utiliser aucune bibliotheque de structures de donnees. Toutes les structures (table de hachage, listes chainees simple et doublement chainee) sont implementees from scratch.

Projet realise dans le cadre du cours **Algorithmique et Structures de Donnees (ASD)** -- Licence GLSI / DIC.

---

## Fonctionnalites

- Stockage cle-valeur en memoire avec acces en **O(1)**
- Support de deux types de donnees : **STRING** et **LIST**
- Table de hachage avec fonction **DJB2** et resolution des collisions par chainage separe
- Liste doublement chainee pour les operations LPUSH / RPUSH / LPOP / RPOP en O(1)
- Interpreteur de commandes interactif (REPL) avec insensibilite a la casse
- Detection des erreurs de type (WRONGTYPE)
- Liberation complete de la memoire a la fermeture

---

## Architecture

```
alpha_redis/
+-- include/
|   +-- structures.h     # types Node, DNode, DList, ValueType
|   +-- hashtable.h      # interface HashTable + operations
|   +-- interpreter.h    # interface du REPL
+-- src/
|   +-- structures.c     # DList doublement chainee + Node
|   +-- hashtable.c      # DJB2 + table de hachage + SET/GET/DEL/LPUSH...
|   +-- interpreter.c    # parser, dispatcher, boucle REPL
|   +-- main.c           # point d'entree
+-- tests/
|   +-- test_structures.c    # 22 tests etape 1
|   +-- test_hashtable.c     # 21 tests etape 2
|   +-- test_interpreter.c   # 23 tests etape 3
|   +-- test_memory.c        # 13 tests de stress memoire
+-- DOCUMENT.md          # documentation technique complete
+-- FEUILLE_DE_ROUTE.md  # journal de developpement
+-- Makefile
```

---

## Compilation

```bash
gcc -Wall -Wextra -g -o alpha_redis.exe src/main.c src/structures.c src/hashtable.c src/interpreter.c
```

---

## Lancement

```bash
.\alpha_redis.exe
```

```
========================================
  alpha-Redis  -  moteur NoSQL in-memory
  Commandes : SET GET DEL LPUSH RPUSH
              LPOP RPOP EXIT
========================================
alpha-redis>
```

---

## Commandes disponibles

### Operaions sur les chaines

| Commande | Syntaxe | Reponse | Description |
|----------|---------|---------|-------------|
| SET | `SET key value` | `OK` | Stocke ou ecrase une valeur |
| GET | `GET key` | `"value"` ou `(nil)` | Recupere la valeur d'une cle |
| DEL | `DEL key` | `(integer) 1` ou `0` | Supprime une cle |

### Operations sur les listes

| Commande | Syntaxe | Reponse | Description |
|----------|---------|---------|-------------|
| LPUSH | `LPUSH key value` | `(integer) n` | Insere en tete de liste |
| RPUSH | `RPUSH key value` | `(integer) n` | Insere en queue de liste |
| LPOP | `LPOP key` | `"value"` ou `(nil)` | Extrait la tete de liste |
| RPOP | `RPOP key` | `"value"` ou `(nil)` | Extrait la queue de liste |

### Controle

| Commande | Description |
|----------|-------------|
| `EXIT` / `QUIT` | Quitte le programme et libere la memoire |

---

## Exemple de session

```
alpha-redis> SET name alice
OK
alpha-redis> GET name
"alice"
alpha-redis> SET name bob
OK
alpha-redis> GET name
"bob"
alpha-redis> DEL name
(integer) 1
alpha-redis> GET name
(nil)
alpha-redis> RPUSH tasks eat
(integer) 1
alpha-redis> RPUSH tasks code
(integer) 2
alpha-redis> LPUSH tasks wake_up
(integer) 3
alpha-redis> LPOP tasks
"wake_up"
alpha-redis> RPOP tasks
"code"
alpha-redis> SET monkey banana
OK
alpha-redis> LPUSH monkey oops
(error) WRONGTYPE key holds a string, not a list
alpha-redis> EXIT
Bye.
```

---

## Structures de donnees internes

### Table de hachage

```
buckets[0]    --> Node("city", STRING, "Paris") --> NULL
buckets[1]    --> NULL
buckets[2]    --> Node("tasks", LIST, DList*)   --> Node("x", STRING, "42") --> NULL
                                   |
                                DList
                                head --> ["eat"] <--> ["code"] <--> ["sleep"] <-- tail
...
buckets[1023] --> NULL
```

- 1024 buckets (puissance de 2)
- Fonction de hachage DJB2 : `hash = hash * 33 + c` pour chaque caractere
- Collisions gerees par chainage separe

### Liste doublement chainee

```
LPUSH -->  [wake_up] <--> [eat] <--> [code]  <-- RPUSH
LPOP  <--  head                       tail   --> RPOP
```

Chaque extremite est accessible en O(1) grace aux pointeurs `head` et `tail`.

---

## Tests

Compiler et lancer chaque suite de tests :

```bash
# Etape 1 - structures de base
gcc -Wall -Wextra -g -o test_structures.exe tests/test_structures.c src/structures.c
.\test_structures.exe

# Etape 2 - table de hachage
gcc -Wall -Wextra -g -o test_hashtable.exe tests/test_hashtable.c src/structures.c src/hashtable.c
.\test_hashtable.exe

# Etape 3 - interpreteur
gcc -Wall -Wextra -g -o test_interpreter.exe tests/test_interpreter.c src/structures.c src/hashtable.c src/interpreter.c
.\test_interpreter.exe

# Etape 4 - stress memoire
gcc -Wall -Wextra -g -o test_memory.exe tests/test_memory.c src/structures.c src/hashtable.c src/interpreter.c
.\test_memory.exe
```

Resultats attendus :

```
Etape 1 : 22 passes, 0 echoues
Etape 2 : 21 passes, 0 echoues
Etape 3 : 23 passes, 0 echoues
Etape 4 : 13 passes, 0 echoues
---------------------------------
Total   : 79 passes, 0 echoues
```

---

## Choix techniques

**DJB2** -- fonction de hachage simple et efficace, excellente distribution sur les chaines courtes, tres peu de collisions en pratique.

**1024 buckets** -- puissance de 2, facteur de charge moyen inferieur a 1 pour une utilisation normale, longueur moyenne des chaines de collision inferieure a 1.

**Union dans Node** -- un seul noeud peut contenir soit une STRING soit une LIST, sans gaspillage memoire. Le champ `type` garantit un acces toujours correct.

**Gestion memoire** -- chaque `malloc` a son `free` correspondant. `ht_free` libere recursivement l'integralite de la table. LPOP/RPOP transferent la propriete de la chaine a l'appelant.
