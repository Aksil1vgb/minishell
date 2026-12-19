# minishell

Un interpréteur de commandes minimal en C, écrit pour comprendre comment un terminal lance les programmes. Projet personnel lié au cours d'introduction aux systèmes d'exploitation (L3 Informatique, Université de Rouen Normandie).

**État : en cours.**

## Ce qui marche

- Affichage de l'invite, lecture d'une ligne avec `getline`, sortie propre en fin d'entrée (Ctrl+D)

## La suite

- Découper la commande en mots
- Lancer le programme demandé (`fork`, `execvp`, `waitpid`)
- Commandes internes `cd` et `exit`
- Tubes entre deux programmes, redirections vers des fichiers
- Gestion de Ctrl+C

## Compiler

```bash
make
./minishell
```

C23, compilé avec `-Wall -Wextra -Werror -pedantic`.
