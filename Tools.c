#include "Analyzer.h"
#include "SymbolTable.h"
#include "Tokenizer.h"
#include "VMWriter.h"
#include "hashtable.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

HashTable *hashtable;
char is_symbol[256] = {0};

void init_hashtable() {
  printf("init_hashtable......\n");

  hashtable = creat_table();
  for (int i = 0; i < keywords_cnt; i++) {
    ht_set(hashtable, (char *)keywords[i], i);
    printf("keywords[%d]: %s  ht_get: %d\n", i, keywords[i],
           ht_get(hashtable, (char *)keywords[i]));
  }

  printf("init_hashtable complete\n");
}

// Optimize comparison speed
void init_symbol_map() {
  printf("init_symbol_map......\n");
  for (int i = 0; i < symbols_cnt; i++) {
    is_symbol[(unsigned char)symbols[i][0]] = 1;
  }
  printf("init_symbol_map complete\n");
}

int checkfp(FILE *fp) {
  if (fp == NULL) {
    printf("fp occuer error\n");
    return 0;
  }
  return 1;
}

FILE *openfile(const char *path, const char *mode) {
  fprintf(stderr, "Open file: %s, mode: %s\n", path, mode);
  FILE *fp = fopen(path, mode);
  if (!checkfp(fp))
    return 0;
  return fp;
}

int closefile(FILE *fp) { return fclose(fp); }

int is_dir(const char *path) {
  struct stat path_stat;
  if (stat(path, &path_stat) != 0) {
    return 0;
  }
  return S_ISDIR(path_stat.st_mode);
}

int is_file(const char *path) {
  struct stat st;
  if (stat(path, &st) != 0) {
    return 0;
  }
  return S_ISREG(st.st_mode);
}

int has_suffix(const char *s, const char *suffix) {
  size_t n = strlen(s), m = strlen(suffix);
  return n >= m && strcmp(s + (n - m), suffix) == 0;
}

char *get_name(const char *name, const char *suffix) {
  static char name_buf[256];
  size_t n = strlen(name), m = strlen(suffix);
  if (n <= m)
    return 0;
  for (int i = 0; i < n - m; i++) {
    name_buf[i] = name[i];
  }
  name_buf[n - m] = '\0';

  return name_buf;
}

// NOTE: encounter the address of pointer
char *skipspace(char **data) {
  while (**data && (**data == ' ' || **data == '\t' || **data == '\n' ||
                    **data == '\r')) {
    (*data)++;
  }
  return *data;
}

int skipcomments(const char *data) {
  skipspace((char **)&data);
  if (data[0] == '/' && data[1] == '/') {
    return 1;
  }

  char buf[1024];

  if (data[0] == '/' && data[1] == '*') {
    if (strstr(data, "*/") != NULL) {
      return 2;
    }
    while (strstr(buf, "*/") == NULL) {
      fgets(buf, sizeof(buf), file_in);
    }
    return 2;
  }

  return 0;
}

// but wouldn't push the data pointer
char *getData(const char *data, const char symb) {
  static char buf[1024];
  int cnt = 0;

  if (*data == '\0')
    return 0;

  // NOTE: handle the string const
  if (*data == '"') {
    buf[cnt++] = '"';
    (data)++; // skip the first "
  }

  while (*data && (*data != '\0' && *data != symb)) {
    if (is_symbol[(unsigned char)*data] && symb != '"')
      goto end_loop;
    // NOTE: handle the string const
    if (*data == '"')
      goto end_loop;
    if (cnt >= (int)sizeof(buf) - 2) {
      buf[cnt] = '\0';
      fprintf(stderr, "token too long, possible overflow\n");
      break;
    }

    buf[cnt++] = *data;
    (data)++;
  }
end_loop:
  if (symb == '"')
    buf[cnt++] = '"';
  buf[cnt] = '\0';
  return buf;
}

// WARNING: " is special symbol here
// NOTE: when symb is '"', handle the string constant
static char *getDataDP(char **data, const char symb) {
  static char buf[1024];
  int cnt = 0;

  if (**data == '\0')
    return 0;

  // NOTE: handle the string const
  if (**data == '"') {
    buf[cnt++] = '"';
    (*data)++; // skip the first "
  }

  while (**data && (**data != '\0' && **data != symb)) {
    if (is_symbol[(unsigned char)**data] && symb != '"')
      goto end_loop;
    // NOTE: handle the string const
    if (**data == '"')
      goto end_loop;

    if (cnt >= (int)sizeof(buf) - 2) {
      buf[cnt] = '\0';
      fprintf(stderr, "token too long, possible overflow\n");
      break; // 或者 return 0 / exit(1)
    }
    buf[cnt++] = **data;
    (*data)++;
  }
end_loop:
  if (symb == '"')
    buf[cnt++] = '"';
  buf[cnt] = '\0';
  return buf;
}

const char *getSingleToken(char **data) {
  static char buf[1024];

  skipspace(data);

  if (**data == '\0' || **data == '\n')
    return 0;

  // handle the symbol
  if (is_symbol[(unsigned char)**data]) {
    buf[0] = **data;
    buf[1] = '\0';
    (*data)++;
    return buf;
  }

  // handle the string token
  if (**data == '"') {
    char *d = getDataDP(data, '"');
    // printf("String token data: [%s]\n", d);
    (*data)++; // skip the ending "
    return d;
  }

  return getDataDP(data, ' ');
}

const char *getSingleTokenNP(char *data) {
  static char buf[1024];

  skipspace(&data);

  if (*data == '\0' || *data == '\n')
    return 0;

  // handle the symbol
  if (is_symbol[(unsigned char)*data]) {
    buf[0] = *data;
    buf[1] = '\0';
    (data)++;
    return buf;
  }

  // handle the string token
  if (*data == '"') {
    char *d = getData(data, '"');
    // printf("String token data: [%s]\n", d);
    (data)++; // skip the ending "
    return d;
  }

  return getData(data, ' ');
}

const char *SegmentToStr(Segment seg) {

  switch (seg) {
  case V_CONSTANT:
    return "constant";
  case V_ARGUMENT:
    return "argument";
  case V_LOCAL:
    return "local";
  case V_STATIC:
    return "static";
  case V_THIS:
    return "this";
  case V_THAT:
    return "that";
  case V_POINTER:
    return "pointer";
  case V_TEMP:
    return "temp";
  }

  return 0;
}

Segment StrToSegment(char *str) {
  if (strcmp(str, "constant") == 0)
    return V_CONSTANT;
  else if (strcmp(str, "argument") == 0)
    return V_ARGUMENT;
  else if (strcmp(str, "local") == 0)
    return V_LOCAL;
  else if (strcmp(str, "static") == 0)
    return V_STATIC;
  else if (strcmp(str, "this") == 0)
    return V_THIS;
  else if (strcmp(str, "that") == 0)
    return V_THAT;
  else if (strcmp(str, "pointer") == 0)
    return V_POINTER;
  else if (strcmp(str, "temp") == 0)
    return V_TEMP;
  else if (strcmp(str, "field") == 0)
    return V_THIS;
  else if (strcmp(str, "var") == 0)
    return V_LOCAL;
  return -1;
}

Command StrToCommand(char *str) {
  if (strcmp(str, "add") == 0 || strcmp(str, "+") == 0)
    return V_ADD;
  else if (strcmp(str, "sub") == 0 || strcmp(str, "-") == 0)
    return V_SUB;
  else if (strcmp(str, "neg") == 0)
    return V_NEG;
  else if (strcmp(str, "eq") == 0 || strcmp(str, "=") == 0)
    return V_EQ;
  else if (strcmp(str, "gt") == 0 || strcmp(str, ">") == 0)
    return V_GT;
  else if (strcmp(str, "lt") == 0 || strcmp(str, "<") == 0)
    return V_LT;
  else if (strcmp(str, "and") == 0 || strcmp(str, "&") == 0)
    return V_AND;
  else if (strcmp(str, "or") == 0 || strcmp(str, "|") == 0)
    return V_OR;
  else if (strcmp(str, "not") == 0 || strcmp(str, "~") == 0)
    return V_NOT;
  else if (strcmp(str, "*") == 0)
    return V_MULT;
  else if (strcmp(str, "/") == 0)
    return V_DIV;
  return -1;
}

const char *CommandToStr(Command cmd) {
  switch (cmd) {
  case V_ADD:
    return "add";
  case V_SUB:
    return "sub";
  case V_NEG:
    return "neg";
  case V_EQ:
    return "eq";
  case V_GT:
    return "gt";
  case V_LT:
    return "lt";
  case V_AND:
    return "and";
  case V_OR:
    return "or";
  case V_NOT:
    return "not";
  case V_MULT:
    return "Math.multiply";
  case V_DIV:
    return "Math.divide";
  }

  return 0;
}

Segment KindToSegment(Kind_t kind){
  switch (kind) {
  case K_STATIC:
    return V_STATIC;
  case K_FIELD:
    return V_THIS;
  case K_ARG:
    return V_ARGUMENT;
  case K_VAR:
    return V_LOCAL;
  case K_NONE:
    return -1;
  }
}
