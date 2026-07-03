# alpha-Redis -- Moteur de stockage NoSQL In-Memory

**Projet ASD -- Licence GLSI / DIC**
**Email :** ibrahima.gaye.upa@gmail.com | **Objet :** `LicenceGLSI_ASD` ou `DIC_ASD`
**Date butoir :** 05 juillet 2026

---

## 1. Presentation du projet

alpha-Redis est un moteur de stockage cle-valeur en memoire, inspire de Redis, developpe entierement en **C** sans utiliser de bibliotheques de structures de donnees. Toutes les structures (tableau dynamique, table de hachage, listes chainees) sont implementees from scratch.

---

## 2. Architecture des structures de donnees

### 2.1 Vue d'ensemble

```
HashTable
|
+-- buckets[0]  -->  Node("city", STRING, "Paris") --> NULL
+-- buckets[1]  -->  NULL
+-- buckets[2]  -->  Node("tasks", LIST, DList*) --> Node("x", STRING, "42") --> NULL
|                                   |
|                                DList
|                                head --> DNode("eat") <--> DNode("code") <--> DNode("sleep") <-- tail
|
+-- buckets[1023] --> NULL
```

### 2.2 Table de hachage

```
+------------------+
| HashTable        |
|  buckets[1024]   |  <-- tableau de 1024 pointeurs (ossature principale)
|  size            |
+------------------+
       |
       v  bucket[i]
  +---------+    +---------+    +---------+
  |  Node   | -> |  Node   | -> |  Node   | -> NULL
  |  key    |    |  key    |    |  key    |
  |  type   |    |  type   |    |  type   |
  |  value  |    |  value  |    |  value  |
  +---------+    +---------+    +---------+
  (chainage separe pour les collisions)
```

- **Capacite** : 1024 buckets (puissance de 2)
- **Fonction de hachage** : DJB2
- **Resolution des collisions** : chainage separe (liste chainee simple par bucket)
- **Complexite** : SET, GET, DEL en **O(1)** amorti

### 2.3 Fonction de hachage DJB2

```c
unsigned long djb2(const char *key) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*key++))
        hash = ((hash << 5) + hash) + c;  // hash * 33 + c
    return hash;
}
index = djb2(key) % 1024;
```

DJB2 parcourt chaque caractere de la cle et accumule un nombre via la formule `hash * 33 + c`. Le resultat est reduit dans [0, 1023] par modulo. Cette fonction offre une distribution uniforme sur les chaines courtes avec tres peu de collisions.

### 2.4 Noeud de bucket (liste chainee simple)

```c
typedef struct Node {
    char       *key;
    ValueType   type;    // TYPE_STRING ou TYPE_LIST
    union {
        char  *str;      // si TYPE_STRING
        DList *list;     // si TYPE_LIST
    } value;
    struct Node *next;   // prochain noeud dans le bucket
} Node;
```

L'union permet de stocker soit une chaine de caracteres, soit une liste doublement chainee, dans le meme noeud, sans gaspiller de memoire.

### 2.5 Liste doublement chainee (type LIST)

```
head                                           tail
 |                                               |
 v                                               v
+--------+    +--------+    +--------+    +--------+
| DNode  | <->| DNode  | <->| DNode  | <->| DNode  |
| "eat"  |    | "code" |    | "work" |    |"sleep" |
+--------+    +--------+    +--------+    +--------+

LPUSH --> insere en head  (O(1))
RPUSH --> insere en tail  (O(1))
LPOP  --> extrait head    (O(1))
RPOP  --> extrait tail    (O(1))
```

---

## 3. Fonctionnement detaille de chaque commande

### 3.1 SET key value

**Usage :** `SET name alice`
**Reponse :** `OK`

**Ce que fait la commande :**
Stocke la valeur `alice` sous la cle `name`. Si la cle existait deja, la valeur est ecrasee. Si elle contenait une liste, la liste est liberee en memoire avant d'etre remplacee.

**Mecanismes internes :**

1. L'interpreteur (`interpreter.c`) recoit la ligne `SET name alice`, la decoupe en tokens : `["SET", "name", "alice"]`.
2. Il appelle `ht_set(ht, "name", "alice")` dans `hashtable.c`.
3. `ht_set` calcule l'index : `index = djb2("name") % 1024`.
4. Il parcourt la liste chainee du bucket `buckets[index]` pour chercher si la cle `"name"` existe deja.
   - Si oui : il libere l'ancienne valeur (`free(node->value.str)`) et affecte la nouvelle via `strdup("alice")`.
   - Si non : il cree un nouveau `Node` avec `node_create_string("name", "alice")`, alloue la cle et la valeur en memoire (`malloc`), et insere le noeud en tete du bucket.
5. `ht->size` est incremente seulement si c'est une nouvelle cle.

```
avant SET :   buckets[index] --> NULL

apres SET :   buckets[index] --> Node("name", STRING, "alice") --> NULL
```

---

### 3.2 GET key

**Usage :** `GET name`
**Reponse :** `"alice"` ou `(nil)` si absente

**Ce que fait la commande :**
Recherche la cle dans la table et retourne sa valeur. Ne modifie rien en memoire.

**Mecanismes internes :**

1. L'interpreteur appelle `ht_get(ht, "name")`.
2. `ht_get` calcule `index = djb2("name") % 1024` -- le meme index que lors du SET.
3. Il parcourt la liste chainee du bucket jusqu'a trouver un noeud dont `strcmp(node->key, "name") == 0`.
4. Si trouve et que le type est `TYPE_STRING`, retourne le pointeur `node->value.str`.
5. Si non trouve, retourne `NULL`, ce que l'interpreteur affiche comme `(nil)`.

Le pointeur retourne pointe directement dans la memoire de la table -- l'appelant ne doit pas le liberer.

```
buckets[index] --> Node("city","Paris") --> Node("name","alice") --> NULL
                                                    ^
                                              GET retourne ce pointeur
```

---

### 3.3 DEL key

**Usage :** `DEL name`
**Reponse :** `(integer) 1` si supprime, `(integer) 0` si absent

**Ce que fait la commande :**
Supprime la cle et libere toute la memoire associee (cle, valeur, noeud).

**Mecanismes internes :**

1. L'interpreteur appelle `ht_del(ht, "name")`.
2. `ht_del` calcule l'index et parcourt le bucket avec deux pointeurs : `curr` (noeud courant) et `prev` (noeud precedent).
3. Quand il trouve la cle :
   - Si `prev == NULL` : le noeud est en tete, on fait `buckets[index] = curr->next`.
   - Sinon : on fait `prev->next = curr->next` pour deconnecter le noeud.
4. `node_free(curr)` est appele : libere `curr->key`, `curr->value.str` (ou la DList si c'est une liste), puis `curr` lui-meme.
5. `ht->size` est decremente.

```
avant DEL :  buckets[i] --> Node("city") --> Node("name") --> Node("x") --> NULL
                                                  ^
                                             a supprimer

apres DEL :  buckets[i] --> Node("city") --> Node("x") --> NULL
             (Node("name") libere en memoire)
```

---

### 3.4 RPUSH key value

**Usage :** `RPUSH tasks eat`
**Reponse :** `(integer) 1` (taille de la liste apres insertion)

**Ce que fait la commande :**
Insere un element en queue (fin) de la liste associee a la cle. Cree la liste si elle n'existait pas.

**Mecanismes internes :**

1. L'interpreteur appelle `ht_rpush(ht, "tasks", "eat")`.
2. `ht_rpush` appelle `get_or_create_list_node` :
   - Si la cle n'existe pas : cree un `Node` de type `TYPE_LIST` avec une `DList` vide, l'insere dans le bucket.
   - Si la cle existe et est de type `TYPE_LIST` : retourne le noeud existant.
   - Si la cle existe mais est de type `TYPE_STRING` : retourne `NULL` (erreur de type).
3. `dlist_rpush(node->value.list, "eat")` est appele dans `structures.c` :
   - Alloue un nouveau `DNode` avec `malloc`.
   - Copie la valeur `"eat"` avec `strdup`.
   - Le nouveau noeud est branche apres `list->tail` : `tail->next = node`, `node->prev = tail`.
   - `list->tail` est mis a jour pour pointer sur le nouveau noeud.
   - `list->size` est incremente.

```
apres RPUSH tasks eat :
  DList : head --> DNode("eat") <-- tail    size=1

apres RPUSH tasks code :
  DList : head --> DNode("eat") <--> DNode("code") <-- tail    size=2
```

---

### 3.5 LPUSH key value

**Usage :** `LPUSH tasks wake_up`
**Reponse :** `(integer) 3` (si la liste avait deja 2 elements)

**Ce que fait la commande :**
Insere un element en tete (debut) de la liste. Utile pour implementer une pile (LIFO).

**Mecanismes internes :**

1. Meme logique que RPUSH pour trouver ou creer le noeud liste.
2. `dlist_lpush(node->value.list, "wake_up")` dans `structures.c` :
   - Alloue un nouveau `DNode`.
   - Le nouveau noeud est branche avant `list->head` : `node->next = head`, `head->prev = node`.
   - `list->head` est mis a jour pour pointer sur le nouveau noeud.
   - `list->size` est incremente.

```
avant LPUSH :
  head --> DNode("eat") <--> DNode("code") <-- tail

apres LPUSH tasks wake_up :
  head --> DNode("wake_up") <--> DNode("eat") <--> DNode("code") <-- tail
```

---

### 3.6 LPOP key

**Usage :** `LPOP tasks`
**Reponse :** `"wake_up"` ou `(nil)` si vide/absente

**Ce que fait la commande :**
Extrait et retourne l'element en tete de liste, en le supprimant.

**Mecanismes internes :**

1. L'interpreteur appelle `ht_lpop(ht, "tasks")`.
2. `ht_lpop` recupere le noeud via `ht_get_node`, verifie que le type est `TYPE_LIST`.
3. `dlist_lpop(list)` dans `structures.c` :
   - Sauvegarde le pointeur `node->value` (la chaine) pour le retourner.
   - `list->head` est avance vers `head->next`.
   - Si la liste devient vide, `list->tail` est mis a `NULL` aussi.
   - Le `DNode` est libere avec `free(node)` -- mais **pas** la chaine, qui est retournee a l'appelant.
4. L'interpreteur affiche la valeur et appelle `free(val)` pour liberer la chaine.

```
avant LPOP :
  head --> DNode("wake_up") <--> DNode("eat") <-- tail

apres LPOP (retourne "wake_up") :
  head --> DNode("eat") <-- tail
  (DNode("wake_up") libere, chaine "wake_up" retournee puis liberee)
```

---

### 3.7 RPOP key

**Usage :** `RPOP tasks`
**Reponse :** `"code"` ou `(nil)` si vide/absente

**Ce que fait la commande :**
Extrait et retourne l'element en queue de liste, en le supprimant. Symetrique de LPOP.

**Mecanismes internes :**

1. `dlist_rpop(list)` dans `structures.c` :
   - Sauvegarde `tail->value`.
   - `list->tail` recule vers `tail->prev`.
   - Si la liste devient vide, `list->head` est mis a `NULL`.
   - Le `DNode` est libere.
2. La chaine est retournee a l'interpreteur qui l'affiche puis la libere.

```
avant RPOP :
  head --> DNode("eat") <--> DNode("code") <-- tail

apres RPOP (retourne "code") :
  head --> DNode("eat") <-- tail
```

---

### 3.8 Erreur de type (WRONGTYPE)

**Usage :** `SET k string` puis `LPUSH k valeur`
**Reponse :** `(error) WRONGTYPE key holds a string, not a list`

**Mecanismes internes :**

Chaque `Node` possede un champ `type` (TYPE_STRING ou TYPE_LIST). Quand `get_or_create_list_node` est appele, il verifie ce champ. Si `node->type != TYPE_LIST`, il retourne `NULL`. L'interpreteur detecte ce retour et affiche l'erreur. La valeur originale reste intacte en memoire.

---

### 3.9 EXIT

**Usage :** `EXIT`
**Reponse :** `Bye.`

**Mecanismes internes :**

1. L'interpreteur detecte la commande `EXIT` et retourne `-1`.
2. La boucle `while` dans `interpreter_run()` se termine.
3. `main.c` appelle `ht_free(ht)` :
   - Parcourt les 1024 buckets.
   - Pour chaque bucket, parcourt la liste chainee et appelle `node_free()` sur chaque noeud.
   - `node_free()` libere la cle, la valeur (chaine ou DList entiere), puis le noeud.
   - Enfin libere le tableau `buckets` et la `HashTable` elle-meme.
4. Le programme se termine sans aucune fuite memoire.

---

## 4. Exemple d'execution complet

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

## 5. Organisation des fichiers

```
alpha_redis/
+-- include/
|   +-- structures.h    # types Node, DNode, DList, ValueType
|   +-- hashtable.h     # interface HashTable + toutes les operations
|   +-- interpreter.h   # interface du REPL
+-- src/
|   +-- structures.c    # implementation DList + Node
|   +-- hashtable.c     # DJB2 + hash table + operations STRING/LIST
|   +-- interpreter.c   # parser, dispatcher, boucle REPL
|   +-- main.c          # point d'entree
+-- tests/
|   +-- test_structures.c   # 22 tests etape 1
|   +-- test_hashtable.c    # 21 tests etape 2
|   +-- test_interpreter.c  # 23 tests etape 3
|   +-- test_memory.c       # 13 tests de stress etape 4
+-- Makefile
```

---

## 6. Compilation et execution

```bash
# Compiler le serveur
gcc -Wall -Wextra -g -o alpha_redis.exe src/main.c src/structures.c src/hashtable.c src/interpreter.c

# Lancer le serveur interactif
.\alpha_redis.exe

# Compiler et lancer les tests
gcc -Wall -Wextra -g -o test_structures.exe tests/test_structures.c src/structures.c
gcc -Wall -Wextra -g -o test_hashtable.exe  tests/test_hashtable.c  src/structures.c src/hashtable.c
gcc -Wall -Wextra -g -o test_interpreter.exe tests/test_interpreter.c src/structures.c src/hashtable.c src/interpreter.c
gcc -Wall -Wextra -g -o test_memory.exe     tests/test_memory.c     src/structures.c src/hashtable.c src/interpreter.c

.\test_structures.exe
.\test_hashtable.exe
.\test_interpreter.exe
.\test_memory.exe
```

---

## 7. Choix de conception

**Pourquoi DJB2 ?**
Simple a implementer, excellente distribution sur les chaines courtes, tres peu de collisions en pratique. La formule `hash * 33 + c` est efficace car la multiplication par 33 se compile en un decalage binaire plus une addition.

**Pourquoi 1024 buckets ?**
Puissance de 2, ce qui permet de calculer l'index avec un simple modulo. Avec 1024 buckets et un facteur de charge typique inferieur a 1, la longueur moyenne des chaines de collision est inferieure a 1.

**Pourquoi un `union` dans Node ?**
Evite un double pointeur et rend le type de la valeur explicite au niveau du compilateur, ce qui previent les erreurs d'acces. Un `Node` ne peut contenir qu'un seul type a la fois, ce qu'exprime naturellement l'union.

**Gestion memoire :**
Chaque `malloc` a son `free` correspondant. `ht_free` libere recursivement tous les noeuds et leurs valeurs (DList incluse). Les `LPOP`/`RPOP` transferent la propriete de la chaine a l'appelant, qui est responsable du `free` -- exactement comme le fait Redis en interne.
