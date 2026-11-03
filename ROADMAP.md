# Roadmap - minishell

Un mini-shell en C : il affiche une invite, lit une commande, lance le programme demandé, attend qu'il se termine et recommence.
Projet relié au cours d'introduction aux systèmes d'exploitation.

**Période prévue :** semaines 1 à 3, du 2 au 22 novembre 2026.
**Langage :** C (C23), sous Linux (WSL Ubuntu).

## Résultat attendu

- Un shell qui gère : commandes simples, `cd`, `exit`, redirections `>`, `>>`, `<`, pipes `|` (plusieurs à la suite), Ctrl+C sans quitter le shell, Ctrl+D pour quitter.
- Des tests automatiques qui comparent la sortie de minishell à celle de bash.
- Zéro fuite mémoire sous valgrind.
- Un README qui explique comment compiler, utiliser et comment c'est construit.

## Avant de commencer : notions à revoir

À relire dans le cours de systèmes ou dans les pages `man` (dans WSL : `man 2 fork`).

| Notion                   | Appels                                   | Ce qu'il faut comprendre                                                                   |
| ------------------------ | ---------------------------------------- | ------------------------------------------------------------------------------------------ |
| Créer un processus       | `fork(2)`                                | le fils est une copie du père ; `fork` renvoie 0 dans le fils, le pid du fils dans le père |
| Remplacer le programme   | `execvp(3)`                              | ne revient jamais en cas de succès ; cherche le programme dans `PATH`                      |
| Attendre un fils         | `waitpid(2)`, `WIFEXITED`, `WEXITSTATUS` | sans `wait`, le fils reste zombie                                                          |
| Descripteurs de fichiers | `open(2)`, `close(2)`, `dup2(2)`         | 0 = entrée, 1 = sortie, 2 = erreurs ; `dup2(fd, 1)` redirige la sortie                     |
| Tubes                    | `pipe(2)`                                | `fd[0]` en lecture, `fd[1]` en écriture ; il faut fermer les bouts inutilisés              |
| Signaux                  | `sigaction(2)`                           | le shell ignore Ctrl+C, les programmes lancés doivent le recevoir                          |
| Lire une ligne           | `getline(3)`                             | alloue le buffer, à libérer avec `free`                                                    |
| Changer de dossier       | `chdir(2)`, `getenv("HOME")`             |                                                                                            |

Ressource utile : le chapitre « Process API » de _Operating Systems: Three Easy Pieces_ (gratuit en ligne, ostep.org).

## Organisation du dépôt

```
minishell/
├── Makefile
├── README.md
├── include/
│   ├── lexer.h      découpage de la ligne en mots et opérateurs
│   ├── parser.h     construction des commandes et du pipeline
│   ├── exec.h       lancement des processus
│   └── builtins.h   cd, exit
├── src/
│   ├── main.c       la boucle principale
│   ├── lexer.c
│   ├── parser.c
│   ├── exec.c
│   └── builtins.c
└── tests/
    ├── run.sh       compare minishell et bash sur chaque cas
    └── cas/         un fichier par cas de test
```

Garder chaque fichier court et chaque fonction centrée sur une seule tâche. C'est ce qui rend le code lisible pour un recruteur.

### Makefile de départ

```make
CC      = gcc
CFLAGS  = -std=c2x -Wall -Wextra -Werror -pedantic -g -Iinclude
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=obj/%.o)

minishell: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

obj/%.o: src/%.c | obj
	$(CC) $(CFLAGS) -c $< -o $@

obj:
	mkdir -p obj

test: minishell
	bash tests/run.sh

valgrind: minishell
	valgrind --leak-check=full --error-exitcode=1 ./minishell < tests/cas/simple.txt

clean:
	rm -rf obj minishell

.PHONY: test valgrind clean
```

## Les étapes

### Étape 0 - Mise en place (1 soirée)

- [ ] Créer l'arborescence ci-dessus et le Makefile.
- [ ] Un `main.c` qui affiche `minishell$ ` et quitte : vérifier que `make` compile sans avertissement.
- [ ] Ajouter un `.gitignore` (`obj/`, `minishell`).
- [ ] Premier commit.

### Étape 1 - La boucle de lecture (semaine 1)

Objectif : `minishell$ ` s'affiche, on tape une ligne, elle est réaffichée, Ctrl+D quitte proprement.

- [ ] Boucle : afficher l'invite, `getline(&ligne, &taille, stdin)`.
- [ ] `getline` renvoie `-1` à la fin de l'entrée (Ctrl+D) : sortir de la boucle.
- [ ] Retirer le `\n` final.
- [ ] Un seul `free(ligne)` à la fin : `getline` réutilise le buffer à chaque tour.
- [ ] Ignorer les lignes vides.

Point de contrôle : `valgrind ./minishell` puis Ctrl+D ne signale aucune fuite.

### Étape 2 - Découper la ligne (semaine 1)

Objectif : transformer `ls -l  /tmp` en tableau `{"ls", "-l", "/tmp", NULL}`.

- [ ] Écrire un lexer qui parcourt la ligne caractère par caractère et produit des jetons (tokens).
- [ ] Deux types de jetons : MOT et OPÉRATEUR (`|`, `<`, `>`, `>>`).
- [ ] Gérer plusieurs espaces ou tabulations à la suite.
- [ ] Éviter `strtok` : il modifie la chaîne et garde un état caché. Un parcours manuel est plus clair et plus facile à tester.
- [ ] Le tableau `argv` doit finir par `NULL`, c'est ce qu'attend `execvp`.

Structure proposée :

```c
typedef enum { TOK_MOT, TOK_PIPE, TOK_IN, TOK_OUT, TOK_APPEND } type_jeton;

typedef struct {
    type_jeton type;
    char *texte;      // seulement pour TOK_MOT
} jeton;
```

Bonus plus tard : les guillemets (`echo "a b"` donne un seul mot).

### Étape 3 - Lancer une commande simple (semaine 1)

Objectif : `ls -l` fonctionne.

```c
pid_t pid = fork();
if (pid < 0) {
    perror("fork");
} else if (pid == 0) {
    execvp(argv[0], argv);
    perror(argv[0]);          // n'arrive que si execvp échoue
    _exit(127);               // _exit, pas exit, dans le fils
} else {
    int statut;
    waitpid(pid, &statut, 0);
}
```

- [ ] Commande inconnue : afficher `minishell: commande: introuvable` et continuer.
- [ ] Garder le code de retour de la dernière commande (`WEXITSTATUS`), il servira pour `exit` et pour un éventuel `$?`.
- [ ] Comprendre pourquoi on utilise `_exit` dans le fils : `exit` viderait une deuxième fois les buffers de `stdio` hérités du père.

### Étape 4 - Les commandes internes (semaine 1)

`cd` et `exit` ne peuvent pas être lancés dans un fils : un fils qui change de dossier ne change pas le dossier du shell.

- [ ] Avant le `fork`, vérifier si `argv[0]` est une commande interne.
- [ ] `cd` sans argument va dans `$HOME`, `cd dossier` appelle `chdir`, erreur affichée avec `perror`.
- [ ] `exit` quitte avec le dernier code de retour, `exit 3` quitte avec 3.
- [ ] Bonus : `cd -` (garder l'ancien dossier) et `pwd`.

### Étape 5 - Les redirections (semaine 2)

Objectif : `ls > liste.txt`, `ls >> liste.txt`, `wc -l < liste.txt`.

- [ ] Le parser range dans la commande : `char *entree`, `char *sortie`, `bool ajout`.
- [ ] Dans le fils, avant `execvp` :

```c
if (cmd->sortie) {
    int flags = O_WRONLY | O_CREAT | (cmd->ajout ? O_APPEND : O_TRUNC);
    int fd = open(cmd->sortie, flags, 0644);
    if (fd < 0) { perror(cmd->sortie); _exit(1); }
    dup2(fd, STDOUT_FILENO);
    close(fd);
}
```

- [ ] Même principe pour `<` avec `O_RDONLY` et `STDIN_FILENO`.
- [ ] Toujours faire la redirection dans le fils, jamais dans le shell lui-même.
- [ ] Erreur de syntaxe si `>` n'est suivi d'aucun mot.

### Étape 6 - Les pipes (semaine 2)

Commencer par deux commandes (`ls | wc -l`), puis généraliser à N.

Principe pour N commandes :

```
pour i de 0 à N-1 :
    si i < N-1 : créer un tube
    fork
    dans le fils :
        si i > 0     : dup2(lecture du tube précédent, 0)
        si i < N-1   : dup2(écriture du nouveau tube, 1)
        fermer tous les descripteurs de tubes
        appliquer les redirections < > éventuelles
        execvp
    dans le père :
        fermer la lecture du tube précédent
        fermer l'écriture du nouveau tube
        garder la lecture du nouveau tube pour le tour suivant
attendre les N fils
```

- [ ] Tester `ls | wc -l`, puis `cat fichier | grep a | sort | uniq -c`.
- [ ] Piège classique : si un bout d'écriture reste ouvert quelque part, la commande suivante attend indéfiniment la fin de l'entrée. Si le shell se bloque, c'est presque toujours un `close` oublié.
- [ ] Vérifier qu'aucun descripteur ne fuit : `ls -l /proc/self/fd` lancé depuis minishell doit afficher seulement 0, 1, 2 (et celui de `ls`).

### Étape 7 - Les signaux (semaine 2)

Objectif : Ctrl+C arrête le programme en cours (par exemple `sleep 10`) mais pas le shell.

- [ ] Dans le shell : `sigaction` sur `SIGINT` avec un gestionnaire qui affiche simplement un retour à la ligne, ou `SIG_IGN`.
- [ ] Dans chaque fils, avant `execvp` : remettre `SIGINT` à `SIG_DFL`.
- [ ] Ctrl+C sur une invite vide : nouvelle invite, rien d'autre.
- [ ] Ne rien faire de compliqué dans un gestionnaire de signal : seulement des fonctions async-signal-safe (`write`, pas `printf`).

### Étape 8 - Tests automatiques (semaine 3)

- [ ] `tests/cas/` : un fichier texte par cas, contenant des commandes.
- [ ] `tests/run.sh` : pour chaque cas, exécuter `./minishell < cas` et `bash < cas`, comparer avec `diff`, afficher OK ou ÉCHEC, renvoyer un code d'erreur si un test échoue.
- [ ] Cas minimum : commande simple, commande inconnue, `cd` puis `pwd`, chaque redirection, pipe de 2 puis de 4 commandes, ligne vide, espaces multiples, `exit 3`.
- [ ] `make valgrind` sur plusieurs cas : 0 fuite, 0 erreur.
- [ ] GitHub Actions : un workflow qui lance `make`, `make test` et valgrind à chaque push (reprendre celui de Huffman ou Randtext).

### Étape 9 - Finition (semaine 3)

- [ ] README : ce que fait minishell, compilation, exemples, ce qui est géré et ce qui ne l'est pas, architecture en quelques lignes.
- [ ] Une courte démo en GIF en haut du README.
- [ ] Relire le code : noms clairs, fonctions courtes, pas de code mort.
- [ ] Rendre le dépôt public, l'épingler sur GitHub, l'ajouter au portfolio et à LinkedIn.

## Bonus si le temps le permet

- `$?` et les variables d'environnement (`echo $HOME`).
- Guillemets simples et doubles.
- `&&` et `||`.
- Commandes en arrière-plan avec `&`.
- Historique avec la bibliothèque `readline`.

## Pièges fréquents

- Oublier `waitpid` : processus zombies (visibles avec `ps`).
- Oublier de fermer un bout de tube : blocage.
- Lancer `cd` dans un fils : aucun effet.
- Utiliser `exit` au lieu de `_exit` dans le fils.
- Ne pas libérer les jetons et les commandes à chaque tour de boucle : fuites.

## Lien avec les autres projets

minishell sera ensuite une cible du projet **fuzzing-c** : le shell lit son entrée sur `stdin`, ce qui le rend facile à fuzzer. Un code bien testé ici facilitera cette partie.
