# Feuille de route -- alpha-Redis

Suivi complet du developpement : etapes, resultats, problemes et solutions.

---

## Etape 1 -- Structures de donnees de base

### Ce qui a ete fait

Mise en place de toutes les structures de donnees fondamentales du projet, sans utiliser aucune bibliotheque externe.

**Fichiers crees :**
- `include/structures.h` -- definition des types
- `src/structures.c` -- implementation complete
- `tests/test_structures.c` -- suite de tests

**Structures implementees :**

1. `ValueType` : enumeration pour distinguer TYPE_STRING et TYPE_LIST
2. `DNode` : noeud d'une liste doublement chainee (valeur + pointeurs prev/next)
3. `DList` : liste doublement chainee avec head, tail et size
4. `Node` : noeud de liste chainee simple pour les buckets, contenant une cle, un type, et une union (str | list)

**Fonctions implementees :**
- `dlist_create` : alloue et initialise une DList vide
- `dlist_lpush` : insere un DNode en tete en O(1)
- `dlist_rpush` : insere un DNode en queue en O(1)
- `dlist_lpop` : extrait et retourne la valeur en tete en O(1)
- `dlist_rpop` : extrait et retourne la valeur en queue en O(1)
- `dlist_free` : libere tous les DNode et la DList
- `node_create_string` : cree un Node de type STRING
- `node_create_list` : cree un Node de type LIST avec une DList vide
- `node_free` : libere un Node et sa valeur (string ou DList)

### Resultat obtenu

```
Resultat : 22 passes, 0 echoues
```

Tous les cas testes : lpush/rpush, lpop/rpop, liste vide, liberation memoire, creation de noeuds string et list.

### Problemes rencontres

Aucun probleme majeur a cette etape.

---

## Etape 2 -- Table de hachage

### Ce qui a ete fait

Implementation du coeur du moteur : la table de hachage avec la fonction DJB2, le tableau de buckets et toutes les operations cle-valeur.

**Fichiers crees :**
- `include/hashtable.h` -- interface publique
- `src/hashtable.c` -- implementation
- `tests/test_hashtable.c` -- suite de tests

**Elements implementes :**

1. `HashTable` : structure contenant un tableau de 1024 pointeurs `Node*` et un compteur `size`
2. `djb2` : fonction de hachage qui transforme une chaine en index [0, 1023]
3. `ht_create` / `ht_free` : allocation et liberation complete de la table
4. `ht_set` : insertion ou mise a jour d'une cle STRING
5. `ht_get` : recherche d'une cle, retourne NULL si absente
6. `ht_del` : suppression d'une cle avec liberation memoire
7. `ht_get_node` : acces interne au Node (utile pour les operations LIST)
8. `ht_lpush` / `ht_rpush` : insertion dans une liste associee a une cle
9. `ht_lpop` / `ht_rpop` : extraction depuis une liste associee a une cle

**Gestion des collisions :**
Chainage separe -- quand deux cles ont le meme index, elles sont stockees dans la meme liste chainee du bucket. La recherche parcourt cette liste avec `strcmp` pour trouver la bonne cle.

### Resultat obtenu

```
Resultat : 21 passes, 0 echoues
```

Test de collision inclus : 2000 cles inserees dans une table de 1024 buckets, toutes retrouvees correctement.

### Problemes rencontres

Aucun probleme majeur a cette etape.

---

## Etape 3 -- Interpreteur de commandes (REPL)

### Ce qui a ete fait

Implementation du parser et de la boucle REPL (Read-Eval-Print Loop) qui lit les commandes depuis stdin et dispatche vers les bonnes fonctions.

**Fichiers crees :**
- `include/interpreter.h` -- interface
- `src/interpreter.c` -- implementation du parser et dispatcher
- `src/main.c` -- point d'entree du programme
- `tests/test_interpreter.c` -- suite de tests

**Elements implementes :**

1. `tokenize` : decoupe une ligne en tokens separes par des espaces (max 4 tokens)
2. `to_upper` : convertit la commande en majuscules pour l'insensibilite a la casse
3. `interpreter_exec` : dispatcher qui identifie la commande et appelle la bonne fonction
4. `interpreter_run` : boucle REPL -- lit stdin, appelle exec, affiche le prompt
5. Gestion des erreurs : mauvais nombre d'arguments, commande inconnue, erreur de type WRONGTYPE

**Commandes supportees :** SET, GET, DEL, LPUSH, RPUSH, LPOP, RPOP, EXIT, QUIT

### Resultat obtenu

```
Resultat : 23 passes, 0 echoues
```

Tests couvrant : SET/GET/DEL, liste complète LPUSH/RPUSH/LPOP/RPOP, erreur de type, mauvais usage, insensibilite a la casse, EXIT.

### Problemes rencontres

**Probleme 1 : stdout non reassignable sur Windows**

Lors de l'ecriture des tests, la strategie initiale consistait a rediriger `stdout` vers un buffer pour capturer la sortie des commandes :

```c
// Tentative initiale -- NE COMPILE PAS sur MinGW/Windows
FILE *old = stdout;
stdout = fopen("tmp.txt", "w");  // erreur : lvalue required
```

Sur Windows avec MinGW, `stdout` est une macro et non une variable -- on ne peut pas lui assigner une nouvelle valeur.

**Solution appliquee :**
Modifier la signature de `interpreter_exec` pour accepter un parametre `FILE *out` au lieu d'ecrire directement sur `stdout`. Les tests passent alors un fichier temporaire (`tmpfile()`), et le programme principal passe `stdout`.

```c
// Avant
int interpreter_exec(HashTable *ht, const char *line);

// Apres
int interpreter_exec(HashTable *ht, const char *line, FILE *out);
```

---

## Etape 4 -- Tests de stress memoire

### Ce qui a ete fait

Suite de tests intensifs pour valider la robustesse de la gestion memoire sous charge.

**Fichier cree :**
- `tests/test_memory.c`

**Tests implementes :**

1. `test_cycle_insert_delete` : 10 000 insertions, 10 000 suppressions, puis 500 reinsertions -- verifie que la table reste coherente apres des cycles complets
2. `test_overwrite_list_with_string` : SET sur une cle qui contient une LIST -- verifie que la DList est correctement liberee avant d'etre remplacee
3. `test_long_list` : 5 000 RPUSH suivis de 5 000 RPOP -- verifie l'ordre et la liberation
4. `test_similar_keys` : cles avec prefixes communs (`user:1:name`, `user:1:email`...) -- verifie l'absence de confusion entre cles proches
5. `test_full_session` : session complete simulee via l'interpreteur -- verifie la coherence de bout en bout

### Resultat obtenu

```
Resultat : 13 passes, 0 echoues
```

### Problemes rencontres

**Probleme : AddressSanitizer non disponible**

La premiere tentative pour detecter les fuites memoire utilisait AddressSanitizer :

```bash
gcc -fsanitize=address ...
# erreur : cannot find -lasan
```

MinGW 6.3 (la version installee) ne supporte pas ASan car il manque la bibliotheque `libasan`.

**Solution appliquee :**
Remplacement par des tests de stress manuels : cycles insert/delete massifs, liberation de listes longues, ecrasement de types. Si le programme se termine sans crash et avec des resultats corrects, la gestion memoire est validee comportementalement.

---

## Etape 5 -- Corrections liees a Windows

### Probleme 1 : bug CRLF dans le REPL

**Symptome observe :**
Au lancement du programme en mode interactif, chaque commande tapee produisait des erreurs incomprehensibles :

```
alpha-redis> SET name alice
(error) unknown command 'ALPHA-REDIS>'
alpha-redis> OK
(error) unknown command 'OK'
```

Le programme semblait relire ses propres sorties comme des commandes.

**Cause identifiee :**
Windows envoie les fins de ligne en `\r\n` (CRLF). Le code ne retirait que `\n` :

```c
if (line[len-1] == '\n') line[len-1] = '\0';
// le \r restait dans le buffer
```

Le `\r` residuel faisait revenir le curseur en debut de ligne, ce qui donnait l'illusion visuelle que le prompt etait reinterprete comme une commande.

**Solution appliquee :**
Retrait explicite du `\r` apres le `\n` :

```c
if (len > 0 && line[len-1] == '\n') line[--len] = '\0';
if (len > 0 && line[len-1] == '\r') line[--len] = '\0';
```

---

### Probleme 2 : caracteres bizarres dans le terminal

**Symptome observe :**
Les messages contenant des accents ou des caracteres speciaux s'affichaient en charabia :

```
╬▒-Redis ÔÇö Tests
R├®sultat : 22 pass├®s
```

**Cause identifiee :**
Le terminal Windows utilise par defaut la page de code CP850, incompatible avec l'encodage UTF-8 utilise dans les fichiers source. Les caracteres `é`, `è`, `à`, `α`, `—` sont encodes sur plusieurs octets en UTF-8, que CP850 interprete comme plusieurs caracteres ASCII independants.

**Solution appliquee :**
Remplacement de tous les accents et caracteres speciaux dans les messages affichables par des equivalents ASCII purs :

- `é` → `e`, `è` → `e`, `à` → `a`
- `α` → `alpha`
- `—` → `-`
- `Résultat` → `Resultat`, `passés` → `passes`, etc.

Tous les fichiers `.c` contenant des `printf` ont ete mis a jour.

---

## Resume global

| Etape | Fichiers | Tests | Statut |
|-------|----------|-------|--------|
| 1 - Structures de base | structures.h, structures.c | 22/22 | OK |
| 2 - Table de hachage | hashtable.h, hashtable.c | 21/21 | OK |
| 3 - Interpreteur REPL | interpreter.h, interpreter.c, main.c | 23/23 | OK |
| 4 - Tests memoire | test_memory.c | 13/13 | OK |
| 5 - Corrections Windows | interpreter.c, main.c, tests/*.c | -- | OK |

**Total : 79 tests passes, 0 echoues.**
