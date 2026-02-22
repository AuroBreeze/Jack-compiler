#ifndef _HASHTABLE_H
#define _HASHTABLE_H

#define TABLE_SIZE 100

// hash node
typedef struct Node {
  char *key;
  int value;
  struct Node *next;
} Node;

// hash table
typedef struct {
  Node *buckets[TABLE_SIZE];
} HashTable;

extern HashTable *hashtable;

HashTable *creat_table();
void ht_set(HashTable *ht, char *key, int value);
int ht_get(HashTable *ht, char *key);

#endif
