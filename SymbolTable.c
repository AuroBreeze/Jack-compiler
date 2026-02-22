#include "SymbolTable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SymbolTable *symbolTable_class;
SymbolTable *symbolTable_subroutine;

Kind_t kind_class[BUCKETS] = {K_STATIC, K_FIELD};
Kind_t Kind_subroutine[BUCKETS] = {K_ARG, K_VAR};

/*
symbolTable_class (SymbolTable*)
└─ buckets[2]
   ├─ buckets[0] -> SymbolKind(kind=STATIC, size=?, next=...)
   │              └─ next: Symbol_Node
   └─ buckets[1] -> SymbolKind(kind=FIELD,  size=?, next=...)
                  └─ next: Symbol_Node

symbolTable_subroutine (SymbolTable*)
└─ buckets[2]
   ├─ buckets[0] -> SymbolKind(kind=ARG, size=?, next=...)
   │              └─ next: Symbol_Node
   └─ buckets[1] -> SymbolKind(kind=VAR, size=?, next=...)
                  └─ next: Symbol_Node
*/

static const char *KindToStr(Kind_t k) {
  switch (k) {
  case K_STATIC:
    return "STATIC";
  case K_FIELD:
    return "FIELD";
  case K_ARG:
    return "ARG";
  case K_VAR:
    return "VAR";
  case K_NONE:
    return "NONE";
  default:
    return "UNKNOWN";
  }
}

Kind_t StrToKind(char *str) {
  if (strcmp(str, "static") == 0)
    return K_STATIC;
  else if (strcmp(str, "field") == 0)
    return K_FIELD;
  else if (strcmp(str, "arg") == 0)
    return K_ARG;
  else if (strcmp(str, "var") == 0)
    return K_VAR;
  else
    return K_NONE;
}

int init_symbol_table() {
  printf("init_symbol_table......\n");

  symbolTable_class = (SymbolTable *)malloc(sizeof(SymbolTable));
  symbolTable_subroutine = (SymbolTable *)malloc(sizeof(SymbolTable));
  if (symbolTable_class == NULL || symbolTable_subroutine == NULL) {
    return -1;
  }

  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = (SymbolKind *)malloc(sizeof(SymbolKind));
    if (temp == NULL)
      return -1;
    temp->kind = kind_class[i];
    temp->next = NULL;
    temp->size = 0;

    symbolTable_class->buckets[i] = temp;
  }
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = (SymbolKind *)malloc(sizeof(SymbolKind));
    if (temp == NULL)
      return -1;
    temp->kind = Kind_subroutine[i];
    temp->next = NULL;
    temp->size = 0;

    symbolTable_subroutine->buckets[i] = temp;
  }

  printf("init_symbol_table done\n");
  return 1;
}

// NOTE: only free the content and keep the head node that will use the table
int reset_symbol_table(SymbolTable *symbolTable) {
  if (symbolTable == NULL) {
    printf("reset_symbol_table error\n");
    return -1;
  }

  for (int i = 0; i < BUCKETS; ++i) {
    SymbolKind *temp = symbolTable->buckets[i];
    if (temp) {
      Symbol_Node *node = temp->next;

      temp->next = NULL;
      temp->size = 0;

      while (node) {
        Symbol_Node *next = node->next;
#ifdef PRINTF_DEL
        printf("free: %s %s %d\n", node->name, node->type, node->index);
#endif
        free(node->name);
        free(node->type);
        free(node);
        node = next;
      }
    }
  }
  return 1;
}

int define_symbol(char *name, char *type, Kind_t kind) {
  SymbolTable *target = (kind == K_STATIC || kind == K_FIELD)
                            ? symbolTable_class
                            : symbolTable_subroutine;
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = target->buckets[i];
    if (temp->kind == kind) {
      int size = target->buckets[i]->size++;

      Symbol_Node *node = (Symbol_Node *)malloc(sizeof(Symbol_Node));

      if (node == NULL)
        return -1;

      node->name = strdup(name);
      node->type = strdup(type);
      node->index = size;
      node->next = temp->next;

      target->buckets[i]->next = node;

      return 1;
    }
  }

  return -1;
}

// NOTE: Count starting from 1
// NONE is 0, one is 1
int varCount(Kind_t kind) {
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp_class = symbolTable_class->buckets[i];
    SymbolKind *temp_sub = symbolTable_subroutine->buckets[i];
    if (temp_class->kind == kind) {
      return temp_class->size;
    }
    if (temp_sub->kind == kind) {
      return temp_sub->size;
    }
  }
  return 0;
}

// NOTE: Pay attention to the search order: local first, then global.
Kind_t kindOf(char *name) {
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = symbolTable_subroutine->buckets[i];
    Symbol_Node *node = symbolTable_subroutine->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return temp->kind;
      }
      node = node->next;
    }
  }

  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = symbolTable_class->buckets[i];
    Symbol_Node *node = symbolTable_class->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return temp->kind;
      }
      node = node->next;
    }
  }
  return K_NONE;
}

char *typeOf(char *name) {
  for (int i = 0; i < BUCKETS; i++) {
    Symbol_Node *node = symbolTable_subroutine->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return node->type;
      }

      node = node->next;
    }
  }

  for (int i = 0; i < BUCKETS; i++) {
    Symbol_Node *node = symbolTable_class->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return node->type;
      }
      node = node->next;
    }
  }

  return 0;
}

int indexOf(char *name) {
  for (int i = 0; i < BUCKETS; i++) {
    Symbol_Node *node = symbolTable_subroutine->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return node->index;
      }
      node = node->next;
    }
  }

  for (int i = 0; i < BUCKETS; i++) {
    Symbol_Node *node = symbolTable_class->buckets[i]->next;
    while (node) {
      if (strcmp(node->name, name) == 0) {
        return node->index;
      }
      node = node->next;
    }
  }
  return -1;
}

int destroy_symbol_table() {
  reset_symbol_table(symbolTable_class);
  reset_symbol_table(symbolTable_subroutine);

  for (int i = 0; i < BUCKETS; i++) {
    free(symbolTable_class->buckets[i]);
    free(symbolTable_subroutine->buckets[i]);
  }

  free(symbolTable_class);
  free(symbolTable_subroutine);
  return 1;
}

int PrintClassTable() {
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = symbolTable_class->buckets[i];

    printf("symbolTable_class  kind: %s size: %d\n", KindToStr(temp->kind),
           temp->size);
    Symbol_Node *node = temp->next;
    while (node) {
      printf("name: %s type: %s index: %d\n", node->name, node->type,
             node->index);
      node = node->next;
    }
  }
  printf("\n\n");

  return 1;
}

int PrintSubrTable() {
  for (int i = 0; i < BUCKETS; i++) {
    SymbolKind *temp = symbolTable_subroutine->buckets[i];

    printf("symbolTable_subroutine  kind: %s size: %d\n", KindToStr(temp->kind),
           temp->size);

    Symbol_Node *node = temp->next;
    while (node) {
      printf("name: %s type: %s index: %d\n", node->name, node->type,
             node->index);
      node = node->next;
    }
  }
  printf("\n\n");

  return 1;
}
