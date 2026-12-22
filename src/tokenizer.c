#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"

t_token *tokenizer(const char *ligne)
{
    if (ligne == nullptr)
    {
        return nullptr;
    }
    t_token *head = nullptr;
    t_token **fin = &head; // 1
    size_t i = 0;
    while (ligne[i] != '\0')
    {
        if (ligne[i] == ' ' || ligne[i] == '\t')
        {
            i++;
        }
        else
        {
            size_t k = i;
            while (ligne[i] != '\0' && ligne[i] != ' ' && ligne[i] != '\t')
            {
                ++i;
            }
            char *mot = strndup(ligne + k, i - k);
            if (mot == nullptr)
            {
                rfree(head);
                return nullptr;
            }
            t_token *tok_mot = malloc(sizeof(*tok_mot)); // 2
            if (tok_mot == nullptr)
            {
                free(mot);
                rfree(head);
                return nullptr;
            }
            tok_mot->type = TOK_MOT;
            tok_mot->texte = mot;
            tok_mot->next = nullptr;
            *fin = tok_mot; // 3
            fin = &tok_mot->next;
        }
    }
    return head;
}

void rfree(t_token *tokens)
{
    while (tokens != nullptr)
    {
        t_token *p = tokens;
        tokens = tokens->next;
        free(p->texte);
        free(p);
    }
}
