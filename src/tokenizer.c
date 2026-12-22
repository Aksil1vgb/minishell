#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"

static t_token *nouveau_token(e_token_type type, char *texte)
{
    t_token *token = malloc(sizeof(*token));
    if (token == nullptr)
    {
        return nullptr;
    }
    token->type = type;
    token->texte = texte;
    token->next = nullptr;
    return token;
}

static bool est_operateur(char c)
{
    return c == '|' || c == '<' || c == '>';
}

t_token *tokenizer(const char *ligne)
{
    if (ligne == nullptr)
    {
        return nullptr;
    }
    t_token *head = nullptr;
    t_token **fin = &head;
    size_t i = 0;
    while (ligne[i] != '\0')
    {
        if (ligne[i] == ' ' || ligne[i] == '\t')
        {
            i++;
        }
        else if (est_operateur(ligne[i]))
        {
            e_token_type type = TOK_PIPE;
            size_t longueur = 1;
            if (ligne[i] == '<' && ligne[i + 1] == '<')
            {
                type = TOK_HEREDOC;
                longueur = 2;
            }
            else if (ligne[i] == '<')
            {
                type = TOK_IN;
            }
            else if (ligne[i] == '>' && ligne[i + 1] == '>')
            {
                type = TOK_APPEND;
                longueur = 2;
            }
            else if (ligne[i] == '>')
            {
                type = TOK_OUT;
            }
            t_token *tok_op = nouveau_token(type, nullptr);
            if (tok_op == nullptr)
            {
                rfree(head);
                return nullptr;
            }
            *fin = tok_op;
            fin = &tok_op->next;
            i += longueur;
        }
        else
        {
            size_t k = i;
            while (ligne[i] != '\0' && ligne[i] != ' ' && ligne[i] != '\t' && !est_operateur(ligne[i]))
            {
                ++i;
            }
            char *mot = strndup(ligne + k, i - k);
            if (mot == nullptr)
            {
                rfree(head);
                return nullptr;
            }
            t_token *tok_mot = nouveau_token(TOK_MOT, mot);
            if (tok_mot == nullptr)
            {
                free(mot);
                rfree(head);
                return nullptr;
            }
            *fin = tok_mot;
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
