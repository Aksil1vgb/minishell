#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        if (line[0] != '\0')
            printf("%s\n", line);
        afficher_invite();
    }

    putchar('\n');
    free(line);
    return EXIT_SUCCESS;
}