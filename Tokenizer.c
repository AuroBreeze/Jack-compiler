#define DEBUG
#include "Tokenizer.h"
#include "Analyzer.h"
#include "Tools.h"
#include <stdio.h>
#include <string.h>

// WARNING: The comparison using strcmp requires a complete statement rather
// than passing everything in afterwards
TokenType tokenType(const char *data) {
  if (ht_get(hashtable, (char *)data) != -1)
    return KEYWORD;
  if (is_symbol[(unsigned char)*data])
    return SYMBOL;
  if (data[0] == '"')
    return STRING_CONST;
  if (data[0] >= '0' && data[0] <= '9')
    return INT_CONST;

  return IDENTIFIER;
}

KeyWord keyWord(const char *data, TokenType type) {
  if (type != KEYWORD)
    return KW_SKIP;

  if (strcmp(data, "class") == 0)
    return KW_CLASS;
  if (strcmp(data, "method") == 0)
    return KW_METHOD;
  if (strcmp(data, "function") == 0)
    return KW_FUNCTION;
  if (strcmp(data, "constructor") == 0)
    return KW_CONSTRUCTOR;
  if (strcmp(data, "int") == 0)
    return KW_INT;
  if (strcmp(data, "boolean") == 0)
    return KW_BOOLEAN;
  if (strcmp(data, "char") == 0)
    return KW_CHAR;
  if (strcmp(data, "void") == 0)
    return KW_VOID;
  if (strcmp(data, "var") == 0)
    return KW_VAR;
  if (strcmp(data, "static") == 0)
    return KW_STATIC;
  if (strcmp(data, "field") == 0)
    return KW_FIELD;
  if (strcmp(data, "let") == 0)
    return KW_LET;
  if (strcmp(data, "do") == 0)
    return KW_DO;
  if (strcmp(data, "if") == 0)
    return KW_IF;
  if (strcmp(data, "else") == 0)
    return KW_ELSE;
  if (strcmp(data, "while") == 0)
    return KW_WHILE;
  if (strcmp(data, "return") == 0)
    return KW_RETURN;
  if (strcmp(data, "true") == 0)
    return KW_TRUE;
  if (strcmp(data, "false") == 0)
    return KW_FALSE;
  if (strcmp(data, "null") == 0)
    return KW_NULL;
  if (strcmp(data, "this") == 0)
    return KW_THIS;

  return KW_ERROR;
}

const char *symbol(const char *data, TokenType type) {
  if (type != SYMBOL)
    return 0;
  return data;
}

const char *identifier(const char *data, TokenType type) {
  if (type != IDENTIFIER)
    return 0;
  return data;
}

const int intVal(const char *data, TokenType type) {
  if (type != INT_CONST)
    return 0;
  int num = 0;

  while (*data && (*data != '\n' && *data != '\0')) {
    num = num * 10 + (*data - '0');
    data++;
  }

  return (const int)num;
}

const char *stringVal(const char *data, TokenType type) {
  if (type != STRING_CONST)
    return 0;

  // skip the first "
  ++data;
  static char buf[1024];
  int i=0;
  for (; i < strlen(data); i++) {
    if (data[i] == '"')
      break;
    buf[i] = data[i];
  }
  buf[i] = '\0';
  return buf;
}

int tokenSymbol() {
  if (!checkfp(file_in))
    return -1;
  fprintf(file_output, "<tokens>\n");

  char buf[1024];

  int line_cnt = 1;
  while (fgets(buf, sizeof(buf), file_in)) {
    // skip the comments line
    if (skipcomments(buf) == 1) {
#ifdef DEBUG
      printf("line: %d\t skip the comments\n", line_cnt++);
#endif
      continue;
    } else if (skipcomments(buf) == 2) {
      continue;
    }

    // use the pointer to traverse the buffer
    // that more easy to get the single token and skip space
    char *ptr = buf;
    // NOTE: this use the double pointer to modify the pointer address
    while (*ptr && (*skipspace(&ptr) != '\0')) {
      if (skipcomments(ptr))
        break;

      // handle the string const
      const char *singletoken = getSingleToken(&ptr);
      if (!singletoken)
        continue;
#ifdef DEBUG
      printf("line: %d\t Single token: [%s]\n", line_cnt, singletoken);
#endif

      TokenType type = tokenType(singletoken);

      if (type == KEYWORD) {
        fprintf(file_output, "<keyword> %s </keyword>\n", singletoken);
      }
      if (type == SYMBOL) {
        char *x = 0;
        if (singletoken[0] == '<')
          x = "&lt;";
        if (singletoken[0] == '>')
          x = "&gt;";
        if (singletoken[0] == '&')
          x = "&amp;";
        fprintf(file_output, "<symbol> %s </symbol>\n", x ? x : singletoken);
      }
      if (type == IDENTIFIER) {
        fprintf(file_output, "<identifier> %s </identifier>\n", singletoken);
      }
      if (type == INT_CONST) {
        fprintf(file_output, "<integerConstant> %s </integerConstant>\n",
                singletoken);
      }
      if (type == STRING_CONST) {
        // skip the first and last "
        fprintf(file_output, "<stringConstant> %s </stringConstant>\n",
                stringVal(singletoken, type));
      }
    }
    line_cnt++;
  }

  fprintf(file_output, "</tokens>\n");
  return 0;
}
