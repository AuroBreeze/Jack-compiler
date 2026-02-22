#include "Analyzer.h"
#include "CompilationEngine.h"
#include "SymbolTable.h"
#include "Tools.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>

FILE *file_in;
FILE *file_output;
FILE *vm_output;

void compiler_one_file(const char *path, const char *out_name,
                       const char *vm_out) {
  file_in = openfile(path, "r");
  if (!checkfp(file_in)) {
    closefile(file_in);
    return;
  }

  char vm_out_name[128];
  snprintf(vm_out_name, sizeof(vm_out_name), "%s.vm", get_name(path, ".jack"));

  out_name = out_name ? out_name : "./AnalyzerOut.xml";
  vm_out = vm_out ? vm_out : vm_out_name;;

  file_output = openfile(out_name, "w");
  vm_output = openfile(vm_out, "w");

  if (!checkfp(file_output)) {
    closefile(file_output);
    return;
  }

  if (!checkfp(vm_output)) {
    closefile(file_output);
    closefile(vm_output);
    return;
  }

  printf("Start Analyzering...\n");
  compile_Class();
  printf("Analyzering Finished!\n");

  closefile(file_in);
  closefile(file_output);

  return;
}

void compiler_dir(const char *dir_path) {
  DIR *dir = opendir(dir_path);
  if (!dir) {
    printf("Open dir %s failed!\n", dir_path);
    return;
  }

  struct dirent *entry;

  while ((entry = readdir(dir)) != NULL) {
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
      continue;
    if (!has_suffix(entry->d_name, ".jack"))
      continue;

    // FILE: file_in
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);

    // FILE: file_output
    char name_buf[256];
    char *name = get_name(entry->d_name, ".jack");
    snprintf(name_buf, sizeof(name_buf), "%s/%sJT.xml", dir_path, name);

    // FILE: vm_output
    char vm_out[256];
    snprintf(vm_out, sizeof(vm_out), "%s/%s.vm", dir_path, name);

    if (is_file(full_path)) {
      compiler_one_file(full_path, name_buf, vm_out);
    }
  }

  closedir(dir);
  return;
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    printf("Usage: %s <source file> | <source dir>\n", argv[0]);
    return -1;
  }

  printf("Preload......\n");

  init_symbol_map();
  init_hashtable();
  init_symbol_table();

  printf("Preload complete\n");

  const char *in = argv[1];

  if (is_dir(in))
    compiler_dir(in);
  else if (is_file(in) && has_suffix(in, ".jack"))
    compiler_one_file(in, NULL, NULL);
  else {
    fprintf(stderr, "Input file error: %s\n", in);
    return 1;
  }
  
  destroy_symbol_table();

  return 0;
}
