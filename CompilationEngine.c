#include "CompilationEngine.h"
#include "Analyzer.h"
#include "SymbolTable.h"
#include "Tokenizer.h"
#include "Tools.h"
#include "VMWriter.h"
#include "hashtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char datas[1024];
static int loop_cnt = 0;
static int if_cnt = 0;
static char handling_subroutine[256];

char *className;
char *subroutineName;

static void free_other() {
  loop_cnt = 0;
  if_cnt = 0;
  memset(handling_subroutine, 0, sizeof(handling_subroutine));
}

static int is_fillbuf(char **data) {
  skipspace(data);
  if (**data == '\0')
    return 1;
  return 0;
}

static void fill_buf(char **data) {
  static int line = 1;
  *data = datas;
  if (fgets(*data, sizeof(char) * 1024, file_in)) {
    printf("line: %d\t data: %s", line++, *data);
    writeWithAnnotation(*data);
    return;
  }

  printf("fill_buf error: reach the end of file\n");
  (*data)[0] = '\0';
}

const char *consume(char **data) {
  while ((*skipspace(data) == '\0') || (skipcomments(*data)) ||
         is_fillbuf(data)) {
    fill_buf(data);
  }
  while (**data && (*skipspace(data) != '\0')) {
    while (skipcomments(*data)) {
      fill_buf(data);
    }
    return getSingleToken(data);
  }
  return 0;
}

const char *peek(char **data) {
  // NOTE: must first handle the skipspace then handle the comments
  // otherwise, there will be issues with consumption errors.
  while ((*skipspace(data) == '\0') || skipcomments(*data) || is_fillbuf(data))
    fill_buf(data);

  return getSingleTokenNP(*data);
}

int process_symbol(char **data, char s) {
  if (!is_symbol[(unsigned char)s]) {
    printf("Only use the process_symbol function to handle a single symbol.");
    printf("process_symbol: %c\n", s);
    return 0;
  }

  const char *n = consume(data);
  if (s != n[0]) {
    printf("process_symbol occuer error:\nconsume: %s\ns: %c\n", n, s);
    return -1;
  }
  char *x = NULL;
  if (s == '<')
    x = "&lt;";
  if (s == '>')
    x = "&gt;";
  if (s == '&')
    x = "&amp;";
  if (x == NULL)
    x = (char *)n;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<symbol> %s </symbol>\n", x);
#endif

  return 1;
}

int process_keywords(char **data, char *s) {
  if (ht_get(hashtable, s) == -1) {
    return 0;
  }

  const char *n = consume(data);
  if (strcmp(n, s)) {
    printf("process_keywords occuer error:\nconsume: %s, s: %s\n", n, s);
    return -1;
  }

#ifdef _XML_OUTPUT
  fprintf(file_output, "<keyword> %s </keyword>\n", s);
#endif
  return 1;
}

int process_identifier(char **data) {
  const char *n = consume(data);
#ifdef _XML_OUTPUT
  fprintf(file_output, "<identifier> %s </identifier>\n", n);
#endif
  return 1;
}

int compile_Class() {
  datas[0] = '\0';
  char *data = datas;
  const char *keyword = consume(&data);
  if (strcmp(keyword, "class")) {
    printf("compile_class occuer error: not a class declaration\n");
    return -1;
  }

#ifdef _XML_OUTPUT
  fprintf(file_output, "<class>\n");
  fprintf(file_output, "<keyword> class </keyword>\n"); // handle the class
#endif

  className = strdup((char *)peek(&data));
  process_identifier(&data); // className

  process_symbol(&data, '{');

  compile_classVarDec(&data);
  compile_SubroutineDec(&data);

  process_symbol(&data, '}');

#ifdef _XML_OUTPUT
  fprintf(file_output, "</class>\n");
#endif

  PrintClassTable();
  reset_symbol_table(symbolTable_class);

  free_other();
  free(className);
  return 0;
}

// NOTE:
int compile_classVarDec(char **data) {
  while (1) {
    const char *keyword = peek(data);
    if (strcmp(keyword, "static") && strcmp(keyword, "field")) {
      return 0;
    }

#ifdef _XML_OUTPUT
    fprintf(file_output, "<classVarDec>\n");
#endif

    char *symbol_kind = strdup((char *)peek(data));
    process_keywords(data, (char *)keyword); // static or field

    char *type = strdup((char *)peek(data)); // type
    if (process_keywords(data, type)) {
    } else {
      process_identifier(data);
    }

    char *varName = strdup((char *)peek(data));
    process_identifier(data); // varName

    define_symbol(varName, type, StrToKind(symbol_kind));

    const char *n;
    while ((n = peek(data)) != NULL && strcmp(n, ";") != 0) {
      if (strcmp(n, ",") != 0) {
        return 0;
      }
      free(varName);

      process_symbol(data, ',');
      varName = strdup((char *)peek(data));
      process_identifier(data); // varName
      define_symbol(varName, type, StrToKind(symbol_kind));
      // push static 0(varName.index)
      // writePush(StrToSegment(symbol_kind), indexOf(varName));

      n = peek(data);
    }

    free(symbol_kind);
    free(type);
    free(varName);

    process_symbol(data, ';');

#ifdef _XML_OUTPUT
    fprintf(file_output, "</classVarDec>\n");
#endif
  }

  return 1;
}

int compile_SubroutineDec(char **data) {
  while (1) {
    const char *keyword = peek(data);
    if (strcmp(keyword, "constructor") && strcmp(keyword, "function") &&
        strcmp(keyword, "method")) {
      return 0;
    }

    snprintf(handling_subroutine, sizeof(handling_subroutine), "%s", keyword);

    if (!strcmp(keyword, "method")) {
      // NOTE: Reserve space for the 'this' pointer in advance
      define_symbol("this", className, K_ARG);
    }

#ifdef _XML_OUTPUT
    fprintf(file_output, "<subroutineDec>\n");
#endif

    process_keywords(data, (char *)keyword); // constructor | function | method

    const char *pk = peek(data);
    if (strcmp(pk, "void") == 0 || ht_get(hashtable, (char *)pk) != -1) {
      process_keywords(data, (char *)pk); // void | type
    } else {
      process_identifier(data);
    }

    subroutineName = strdup((char *)peek(data));
    process_identifier(data); // subroutineName

    process_symbol(data, '(');
    compile_ParameterList(data);
    process_symbol(data, ')');

    compile_SubroutineBody(data);

#ifdef _XML_OUTPUT
    fprintf(file_output, "</subroutineDec>\n");
#endif

    PrintSubrTable();
    reset_symbol_table(symbolTable_subroutine);
  }

  return 1;
}

int compile_ParameterList(char **data) {

#ifdef _XML_OUTPUT
  fprintf(file_output, "<parameterList>\n");
#endif

  const char *n = peek(data);
  if (strcmp(n, ")") == 0) {

#ifdef _XML_OUTPUT
    fprintf(file_output, "</parameterList>\n");
#endif
    return 0;
  }

  while (n != NULL && strcmp(n, ")") != 0) {

    char *type = strdup((char *)peek(data));
    if (process_keywords(data, (char *)n)) { // type
    } else {
      process_identifier(data);
    }

    char *varName = strdup((char *)peek(data));
    process_identifier(data); // varName

    define_symbol(varName, type, K_ARG);
    // writePush(StrToSegment("argument"), indexOf(varName));

    n = peek(data);
    if (strcmp(n, ",") == 0) {
      process_symbol(data, ',');
    }

    free(type);
    free(varName);

    n = peek(data);
  }

#ifdef _XML_OUTPUT
  fprintf(file_output, "</parameterList>\n");
#endif
  return 1;
}

int compile_SubroutineBody(char **data) {

#ifdef _XML_OUTPUT
  fprintf(file_output, "<subroutineBody>\n");
#endif

  process_symbol(data, '{');

  compile_VarDec(data);

  char buf[256];
  snprintf(buf, sizeof(buf), "%s.%s", className, subroutineName);
  int size = varCount(K_VAR);

  // if (!strcmp(handling_subroutine, "method")) {
  //   size++;
  // }
  writeFunction(buf, size);

  if (!strcmp(handling_subroutine, "constructor")) {
    writePush(V_CONSTANT, varCount(K_FIELD));
    writeCall("Memory.alloc", 1);
    writePop(V_POINTER, 0);
  }
  if (!strcmp(handling_subroutine, "method")) {
    writePush(V_ARGUMENT, 0);
    writePop(V_POINTER, 0);
  }

  compile_Statements(data);

  process_symbol(data, '}');

#ifdef _XML_OUTPUT
  fprintf(file_output, "</subroutineBody>\n");
#endif
  return 1;
}

int compile_VarDec(char **data) {
  while (1) {
    const char *n = peek(data);
    if (strcmp(n, "var") != 0) {
      return 0;
    }

#ifdef _XML_OUTPUT
    fprintf(file_output, "<varDec>\n");
#endif

    char *symbol_kind = strdup((char *)peek(data));
    process_keywords(data, "var"); // var

    char *type = strdup((char *)peek(data));
    if (ht_get(hashtable, (char *)peek(data)) != -1) {
      process_keywords(data, (char *)peek(data)); // type
    } else {
      process_identifier(data);
    }

    char *varName = strdup((char *)peek(data));
    process_identifier(data); // varName

    define_symbol(varName, type, StrToKind(symbol_kind));
    // writePush(StrToSegment(symbol_kind), indexOf(varName));

    n = peek(data);
    while (strcmp(n, ";") != 0) {
      free(varName);

      process_symbol(data, ',');

      varName = strdup((char *)peek(data));
      process_identifier(data); // varName

      define_symbol(varName, type, StrToKind(symbol_kind));
      // writePush(StrToSegment(symbol_kind), indexOf(varName));
      n = peek(data);
    }

    free(symbol_kind);
    free(type);
    free(varName);

    process_symbol(data, ';');

#ifdef _XML_OUTPUT
    fprintf(file_output, "</varDec>\n");
#endif
  }

  return 1;
}

int compile_Statements(char **data) {

#ifdef _XML_OUTPUT
  fprintf(file_output, "<statements>\n");
#endif

  while (compile_LetStatement(data) || compile_IfStatement(data) ||
         compile_WhileStatement(data) || compile_DoStatement(data) ||
         compile_ReturnStatement(data)) {
  }

#ifdef _XML_OUTPUT
  fprintf(file_output, "</statements>\n");
#endif
  return 1;
}

int compile_LetStatement(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "let") != 0)
    return 0;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<letStatement>\n");
#endif

  process_keywords(data, "let");

  char *varName = strdup((char *)peek(data));
  process_identifier(data); // varName

  int index_table = indexOf(varName);

  n = peek(data);
  int judge = 0;
  if (strcmp(n, "[") == 0) {
    judge = 1;
    writePush(KindToSegment(kindOf(varName)), indexOf(varName));

    process_symbol(data, '[');
    compile_Expression(data);
    process_symbol(data, ']');

    writeArithmetic(V_ADD);
  }

  process_symbol(data, '=');
  compile_Expression(data);
  process_symbol(data, ';');

  if (judge) {
    writePop(V_TEMP, 0);
    writePop(V_POINTER, 1);
    writePush(V_TEMP, 0);
    writePop(V_THAT, 0);
  } else {
    writePop(KindToSegment(kindOf(varName)), index_table);
  }

  free(varName);

#ifdef _XML_OUTPUT
  fprintf(file_output, "</letStatement>\n");
#endif
  return 1;
}

int compile_IfStatement(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "if") != 0)
    return 0;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<ifStatement>\n");
#endif

  int cnt = if_cnt++;
  char buf[256];
  char end_buf[256];
  snprintf(buf, sizeof(buf), "%s.IF_FALSE_%d", className, cnt);
  snprintf(end_buf, sizeof(end_buf), "%s.IF_END_%d", className, cnt);

  process_keywords(data, "if"); // if

  process_symbol(data, '(');
  compile_Expression(data);
  writeArithmetic(V_NOT);
  writeIf(buf);
  process_symbol(data, ')');

  process_symbol(data, '{');
  compile_Statements(data);
  process_symbol(data, '}');
  writeGoto(end_buf);

  writeLabel(buf);
  n = peek(data);
  if (strcmp(n, "else") == 0) {
    process_keywords(data, "else");
    process_symbol(data, '{');
    compile_Statements(data);
    process_symbol(data, '}');
  }

  writeLabel(end_buf);

#ifdef _XML_OUTPUT
  fprintf(file_output, "</ifStatement>\n");
#endif
  return 1;
}

int compile_WhileStatement(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "while") != 0)
    return 0;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<whileStatement>\n");
#endif

  process_keywords(data, "while"); // while
  // NOTE: Obtain the cnt count in a timely manner to prevent label duplication
  // caused by using cnt later when the cnt counter hasn't increased.
  int while_cnt = loop_cnt++;
  char start_buf[256];
  char end_buf[256];
  snprintf(start_buf, sizeof(start_buf), "%s.WHILE_LOOP_%d", className,
           while_cnt);
  writeLabel(start_buf);

  snprintf(end_buf, sizeof(end_buf), "%s.WHILE_END_%d", className, while_cnt);

  // NOTE: The evaluation requires directly checking the value at the top of the
  // stack, so the condition must be written after processing the Expression.
  process_symbol(data, '(');
  compile_Expression(data);
  writeArithmetic(V_NOT);
  writeIf(end_buf);
  process_symbol(data, ')');

  process_symbol(data, '{');
  compile_Statements(data);
  process_symbol(data, '}');

  writeGoto(start_buf);
  writeLabel(end_buf);

#ifdef _XML_OUTPUT
  fprintf(file_output, "</whileStatement>\n");
#endif
  return 1;
}

int compile_DoStatement(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "do") != 0)
    return 0;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<doStatement>\n");
#endif

  process_keywords(data, "do"); // do

  char *Name_1 = strdup((char *)peek(data));
  process_identifier(data); // subroutineName | className | varName

  int method_judge = 0;
  if (indexOf(Name_1) != -1) {
    method_judge = 1;
  }

  n = peek(data);
  // NOTE: method compile
  if (!strcmp(n, "(")) {
    process_symbol(data, '(');

    writePush(V_POINTER, 0);

    char buf[256];
    snprintf(buf, sizeof(buf), "%s.%s", className, Name_1);

    int cnt = compile_ExpressionList(data);
    cnt++;
    writeCall(buf, cnt);
    writePop(V_TEMP, 0);

    process_symbol(data, ')');
    process_symbol(data, ';');

#ifdef _XML_OUTPUT
    fprintf(file_output, "</doStatement>\n");
#endif
    return 1;
  }

  if (!strcmp(n, ".")) {

    process_symbol(data, '.');

    char *Name_2 = strdup((char *)peek(data));
    process_identifier(data); // subroutineName
    char buf[256];

    if (indexOf(Name_1) == -1) {
      snprintf(buf, sizeof(buf), "%s.%s", Name_1, Name_2);
    } else {
      writePush(KindToSegment(kindOf(Name_1)), indexOf(Name_1));
      snprintf(buf, sizeof(buf), "%s.%s", typeOf(Name_1), Name_2);
    }

    process_symbol(data, '(');
    int cnt = compile_ExpressionList(data);
    if (method_judge) {
      cnt++;
    }
    process_symbol(data, ')');
    process_symbol(data, ';');
    writeCall(buf, cnt);
    writePop(V_TEMP, 0);

    free(Name_2);
    free(Name_1);

#ifdef _XML_OUTPUT
    fprintf(file_output, "</doStatement>\n");
#endif
    return 1;
  }

  return 0;
}

int compile_ReturnStatement(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "return") != 0)
    return 0;

#ifdef _XML_OUTPUT
  fprintf(file_output, "<returnStatement>\n");
#endif

  process_keywords(data, "return"); // return

  n = peek(data);
  if (strcmp(n, ";") != 0) {
    compile_Expression(data);
  }

  process_symbol(data, ';');

  writeReturn();
#ifdef _XML_OUTPUT
  fprintf(file_output, "</returnStatement>\n");
#endif
  return 1;
}

int compile_Expression(char **data) {

#ifdef _XML_OUTPUT
  fprintf(file_output, "<expression>\n");
#endif
  compile_Term(data);

  char *n;
  while ((n = strdup(peek(data))) != NULL &&
         (strcmp(n, "+") == 0 || strcmp(n, "-") == 0 || strcmp(n, "*") == 0 ||
          strcmp(n, "/") == 0 || strcmp(n, "&") == 0 || strcmp(n, "|") == 0 ||
          strcmp(n, ">") == 0 || strcmp(n, "<") == 0 || strcmp(n, "=") == 0)) {
    process_symbol(data, n[0]);
    compile_Term(data);

    writeArithmetic(StrToCommand((char *)n));

    free(n);
  }
  free(n);

#ifdef _XML_OUTPUT
  fprintf(file_output, "</expression>\n");
#endif
  return 1;
}

int compile_Term(char **data) {
#ifdef _XML_OUTPUT
  fprintf(file_output, "<term>\n");
#endif

  const char *n = peek(data);
  if (tokenType(n) == STRING_CONST) {

    // FIXME: The string has not been processed yet
    const char *str = stringVal(consume(data), STRING_CONST);

    writePush(V_CONSTANT, strlen(str));
    writeCall("String.new", 1);
    for (int i = 0; i < strlen(str); i++) {
      writePush(V_CONSTANT, (int)str[i]);
      // NOTE: 2 = this pointer and char's number
      writeCall("String.appendChar", 2);
    }

#ifdef _XML_OUTPUT
    fprintf(file_output, "<stringConstant> %s </stringConstant>\n", str);
#endif
    goto end;
  }
  if (tokenType(n) == INT_CONST) {

    int index = intVal(consume(data), INT_CONST);
    writePush(V_CONSTANT, index);

#ifdef _XML_OUTPUT
    fprintf(file_output, "<integerConstant> %d </integerConstant>\n", index);
#endif
    goto end;
  }
  if (compile_KeywordConstant(data)) {
    goto end;
  }

  if (strcmp(n, "(") == 0) {
    process_symbol(data, '(');
    compile_Expression(data);
    process_symbol(data, ')');
    goto end;
  }

  if (tokenType(n) == IDENTIFIER) {
    // NOTE: free it
    char *name = strdup((char *)peek(data));
    process_identifier(data);

    int method_judge = 0;
    if (indexOf(name) != -1) {
      writePush(KindToSegment(kindOf(name)), indexOf(name));
      method_judge = 1;
    }

    n = peek(data);
    if (strcmp(n, "(") == 0) {
      writePush(V_POINTER, 0);
      process_symbol(data, '(');
      int cnt = compile_ExpressionList(data);
      // NOTE: handle the method
      cnt++;
      char buf[256];
      snprintf(buf, sizeof(buf), "%s.%s", typeOf(name), name);
      writeCall(buf, cnt);
      process_symbol(data, ')');
      goto end;
    }

    if (strcmp(n, "[") == 0) {
      // writePush(KindToSegment(kindOf(name)), indexOf(name));
      process_symbol(data, '[');
      compile_Expression(data);
      process_symbol(data, ']');
      writeArithmetic(V_ADD);

      writePop(V_POINTER, 1);
      writePush(V_THAT, 0);
      goto end;
    }

    if (strcmp(n, ".") == 0) {
      process_symbol(data, '.');

      char *name_2 = strdup((char *)peek(data));
      process_identifier(data);
      char buf[256];

      if (method_judge) {
        snprintf(buf, sizeof(buf), "%s.%s", typeOf(name), name_2);
      } else {
        snprintf(buf, sizeof(buf), "%s.%s", name, name_2);
      }

      process_symbol(data, '(');
      // NOTE: function
      int cnt = compile_ExpressionList(data);
      if (method_judge) {
        // NOTE: method
        cnt++;
      }
      process_symbol(data, ')');

      writeCall(buf, cnt);

      free(name_2);
      goto end;
    }
    free(name);
    goto end;
  }

  char *name = strdup((char *)peek(data));
  if (compile_UnaryOp(data)) {
    compile_Term(data);
    if (!strcmp(name, "-"))
      writeArithmetic(V_NEG);
    if (!strcmp(name, "~"))
      writeArithmetic(V_NOT);
    free(name);
    goto end;
  }

end:
#ifdef _XML_OUTPUT
  fprintf(file_output, "</term>\n");
#endif
  return 1;
}

int compile_ExpressionList(char **data) {
#ifdef _XML_OUTPUT
  fprintf(file_output, "<expressionList>\n");
#endif

  int cnt = 1;
  const char *n = peek(data);
  if (strcmp(n, ")") != 0) {
    compile_Expression(data);

    while ((n = peek(data)) != NULL && strcmp(n, ",") == 0) {
      cnt++;
      process_symbol(data, ',');
      compile_Expression(data);
    }
    return cnt;
  }

#ifdef _XML_OUTPUT
  fprintf(file_output, "</expressionList>\n");
#endif
  return 0;
}

int compile_UnaryOp(char **data) {
  const char *n = peek(data);
  if (strcmp(n, "-") == 0 || strcmp(n, "~") == 0) {
    process_symbol(data, n[0]);
    return 1;
  }
  return 0;
}

int compile_KeywordConstant(char **data) {
  const char *n = peek(data);
  int judge = 0;

  if (strcmp(n, "true") == 0) {
    judge = 1;
    writePush(V_CONSTANT, 1);
    writeArithmetic(V_NEG);
  }

  if (strcmp(n, "false") == 0 || strcmp(n, "null") == 0) {
    judge = 1;
    writePush(V_CONSTANT, 0);
  }

  if (strcmp(n, "this") == 0) {
    judge = 1;
    writePush(V_POINTER, 0);
  }

  if (!judge)
    return 0;

  process_keywords(data, (char *)n);
  return 1;
}
