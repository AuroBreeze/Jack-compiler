#ifndef _VMWRITER_H_
#define _VMWRITER_H_

typedef enum {
  V_CONSTANT, // CONSTANT
  V_ARGUMENT, // ARG
  V_LOCAL,    // LCL
  V_STATIC,   // STATIC
  V_THIS,     // THIS
  V_THAT,     // THAT
  V_POINTER,  // POINTER
  V_TEMP      // TMEP
} Segment;

typedef enum {
  V_ADD,
  V_SUB,
  V_NEG,
  V_EQ,
  V_GT,
  V_LT,
  V_AND,
  V_OR,
  V_NOT,
  V_MULT,
  V_DIV
} Command;

void writePush(Segment seg, int index);
void writePop(Segment seg, int index);
void writeArithmetic(Command command);
void writeLabel(char *label);
void writeGoto(char *label);
void writeIf(char *label);
void writeCall(char *name, int nArgs);
void writeFunction(char *name, int nVars);
void writeReturn();
void writeWithAnnotation(char *annotation);

#endif
