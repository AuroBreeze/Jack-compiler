#ifndef _COMPILATION_ENGINE_H_
#define _COMPILATION_ENGINE_H_

extern char *className;

int compile_Class();
int compile_classVarDec(char **data);
int compile_SubroutineDec(char **data);
int compile_ParameterList(char **data);
int compile_SubroutineBody(char **data);
int compile_VarDec(char **data);
int compile_Statements(char **data);
int compile_LetStatement(char **data);
int compile_IfStatement(char **data);
int compile_WhileStatement(char **data);
int compile_DoStatement(char **data);
int compile_ReturnStatement(char **data);
int compile_Expression(char **data);
int compile_Term(char **data);
int compile_ExpressionList(char **data);
int compile_UnaryOp(char **data);
int compile_KeywordConstant(char **data);

#endif
