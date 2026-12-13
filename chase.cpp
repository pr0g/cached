#include "chase.h"
#include "cache.h"

const Node* chase(const Node* current, size_t iterations) {
  for (size_t iter = 0; iter < iterations; ++iter) {
    current = current->next;
    current = current->next;
    current = current->next;
    current = current->next;
  }
  return current;
}
