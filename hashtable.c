#include "hashtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// djb2 hash function
static unsigned long hash(char *str) {
  unsigned long hash = 5381;
  int c;

  while ((c = *str++))
    hash = ((hash << 5) + hash) + c;

  return hash % TABLE_SIZE;
}

static char *my_strdup(const char *s) {
  if (s == NULL)
    return NULL;

  int len = strlen(s) + 1;
  char *new_str = (char *)malloc(len);
  if (new_str)
    memcpy(new_str, s, len);

  return new_str;
}

// NOTE: the hashtable use the malloc to allocate memory, so need to free
HashTable *creat_table() {
  HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
  for (int i = 0; i < TABLE_SIZE; i++) {
    ht->buckets[i] = NULL;
  }
  return ht;
}

void ht_set(HashTable *ht, char *key, int value) {
  int index = hash(key);
  Node *node = ht->buckets[index];

  // if the node had existed, update the value
  while (node) {
    if (strcmp(node->key, key) == 0) {
      node->value = value;

      printf("key: %s  address: %p  ht_get: %s\n", key, node, node->key);
      return;
    }
    node = node->next;
  }

  // if the node not existed, create a new node
  Node *new_node = (Node *)malloc(sizeof(Node));
  if (!new_node) {
    printf("hashtable malloc error\n");
    return;
  }

  new_node->key = my_strdup(key);
  new_node->value = value;
  new_node->next = ht->buckets[index];
  ht->buckets[index] = new_node;

  printf("key: %s  address: %p  ht_get: %s\n", key, new_node, new_node->key);
}

int ht_get(HashTable *ht, char *key) {
  int index = hash(key);
  Node *node = ht->buckets[index];

  while (node != NULL) {
    if (strcmp(node->key, key) == 0) {
      return node->value;
    }
    node = node->next;
  }

  return -1;
}
