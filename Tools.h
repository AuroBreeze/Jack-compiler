#ifndef _TOOLS_H
#define _TOOLS_H

#include <stdio.h>
#include "hashtable.h"
#include "VMWriter.h"
#include "SymbolTable.h"

extern char is_symbol[256];
extern HashTable *hashtable;

int checkfp(FILE *fp);
FILE *openfile(const char *path, const char *mode);
int closefile(FILE *fp);
char *skipspace(char **data);
char *getData(const char *data, const char symb);
int skipcomments(const char *data);
const char *getSingleToken(char **data);
void init_hashtable();
void init_symbol_map();
const char *getSingleTokenNP(char *data);

int is_dir(const char *path);
int is_file(const char *path);
int has_suffix(const char *s, const char *suffix);
char *get_name(const char *name, const char *suffix);

const char *SegmentToStr(Segment seg);
Segment StrToSegment(char *str);
Command StrToCommand(char *str);
const char *CommandToStr(Command cmd);
Segment KindToSegment(Kind_t kind);

#endif
