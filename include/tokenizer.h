#ifndef TOKENIZER_H
#define TOKENIZER_H

typedef enum
{
    TOK_MOT,
    TOK_PIPE,
    TOK_IN,
    TOK_OUT,
    TOK_APPEND,
    TOK_HEREDOC
} e_token_type;

typedef struct t_token t_token;
struct t_token
{
    e_token_type type;
    char *texte;
    t_token *next;
};

t_token *tokenizer(const char *ligne);
void rfree(t_token *tokens);

#endif
