#ifndef TOKENIZER_H
#define TOKENIZER_H

typedef enum { KEYWORD, SYMBOL, IDENTIFIER, INT_CONST, STRING_CONST } TokenType;

typedef enum {
  KW_CLASS,
  KW_METHOD,
  KW_FUNCTION,
  KW_CONSTRUCTOR,
  KW_INT,
  KW_BOOLEAN,
  KW_CHAR,
  KW_VOID,
  KW_VAR,
  KW_STATIC,
  KW_FIELD,
  KW_LET,
  KW_DO,
  KW_IF,
  KW_ELSE,
  KW_WHILE,
  KW_RETURN,
  KW_TRUE,
  KW_FALSE,
  KW_NULL,
  KW_THIS,

  KW_ERROR,
  KW_SKIP
} KeyWord;

static int keywords_cnt = 21;
static const char *keywords[21] = {
    "class", "constructor", "function", "method", "field", "static", "var",
    "int",   "char",        "boolean",  "void",   "true",  "false",  "null",
    "this",  "let",         "do",       "if",     "else",  "while",  "return"};

static int symbols_cnt = 19;
static const char *symbols[19] = {"{", "}", "(", ")", "[", "]", ".", ",", ";", "+",
                               "-", "*", "/", "&", "|", "<", ">", "=", "~"};


int tokenSymbol();
TokenType tokenType(const char *data);
KeyWord keyWord(const char *data, TokenType type);
const char *symbol(const char *data, TokenType type);
const char *identifier(const char *data, TokenType type);
const int intVal(const char *data, TokenType type);
const char *stringVal(const char *data, TokenType type);


#endif
