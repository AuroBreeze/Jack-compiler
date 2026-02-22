#ifndef _SYMBOLTABLE_H_
#define _SYMBOLTABLE_H_

#define BUCKETS 2
#define ARG_C 0     // ARG's position in the array of buckets

typedef enum { K_STATIC, K_FIELD, K_ARG, K_VAR, K_NONE } Kind_t;

extern Kind_t kind_class[BUCKETS];
extern Kind_t Kind_subroutine[BUCKETS];

typedef struct Symbol_Node {
  char *name;
  char *type;
  int index;
  struct Symbol_Node *next;
} Symbol_Node;

typedef struct SymbolKind {
  int size;
  Kind_t kind;
  Symbol_Node *next;
} SymbolKind;

typedef struct SymbolTable {
  SymbolKind *buckets[2];
} SymbolTable;

extern SymbolTable *symbolTable_class;
extern SymbolTable *symbolTable_subroutine;

Kind_t StrToKind(char *str);
int init_symbol_table();
int reset_symbol_table(SymbolTable *symbolTable);
int define_symbol(char *name, char *type, Kind_t kind);
int varCount(Kind_t kind);
Kind_t kindOf(char *name);
char *typeOf(char *name);
int indexOf(char *name);
int destroy_symbol_table();
int PrintClassTable();
int PrintSubrTable();

#endif
