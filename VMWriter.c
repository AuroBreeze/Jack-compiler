#include "VMWriter.h"
#include "Analyzer.h"
#include "Tools.h"
#include <stdio.h>

void writePush(Segment seg, int index) {
  fprintf(vm_output, "push %s %d\n", SegmentToStr(seg), index);
  return;
}

void writePop(Segment seg, int index) {
  fprintf(vm_output, "pop %s %d\n", SegmentToStr(seg), index);
  return;
}

void writeArithmetic(Command command) {

  if (command == V_MULT || command == V_DIV) {
    fprintf(vm_output, "call %s 2\n", CommandToStr(command));
    return;
  }

  fprintf(vm_output, "%s\n", CommandToStr(command));
  return;
}

void writeLabel(char *label) {
  fprintf(vm_output, "label %s\n", label);
  return;
}

void writeGoto(char *label) {
  fprintf(vm_output, "goto %s\n", label);
  return;
}

void writeIf(char *label) {
  fprintf(vm_output, "if-goto %s\n", label);
  return;
}

void writeCall(char *name, int nArgs) {
  fprintf(vm_output, "call %s %d\n", name, nArgs);
  return;
}

void writeFunction(char *name, int nVars) {
  fprintf(vm_output, "function %s %d\n", name, nVars);
  return;
}

void writeReturn() {
  fprintf(vm_output, "return\n");
  return;
}

void writeWithAnnotation(char *annotation){
  fprintf(vm_output, "// %s\n", annotation);
  return;
}
