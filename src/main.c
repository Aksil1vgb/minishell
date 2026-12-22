#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"

static void afficher_invite(void)
{
    printf("minishell$ ");
    fflush(stdout);
}

int main(void)
{
    char *line = nullptr;
    size_t size = 0;

    afficher_invite();
    while (getline(&line, &size, stdin) != -1)
    {
        line[strcspn(line, "\n")] = '\0';
        t_token *tokens = tokenizer(line);
        for (t_token *p = tokens; p != nullptr; p = p->next)
        {
            if (p->type == TOK_MOT)
            {
                printf("[%s]\n", p->texte);
            }
            else
            {
                printf("[OP %d]\n", p->type);
            }
        }
        rfree(tokens);
        afficher_invite();
    }

    putchar('\n');
    free(line);
    return EXIT_SUCCESS;
}