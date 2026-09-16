// Implement list using c
// CreatedAt: 15 Sept 2026
//

#include <stdio.h>  // printf
#include <stdlib.h> // malloc, free
//
// typedef struct {
//   int len;
//   int arr[1000];
// } List;
//
//
// typedef struct N {
//   int val;
//   N *next;
// } LinkedList;
//
//
// void append(List *list, int val) { list->arr[++list->len] = val; }
//
// void insert(List *list, int pos, int val) {
//   int len = list->len;
//
//   for (int i = len; i >= pos; i--) {
//     list->arr[i] = list->arr[i - 1];
//   }
//   list->arr[pos] = val;
//   list->len++;
// }
// void print_list(List *list) {
//
//   for (int i = 0; i < list->len; i++) {
//     printf("%d -> ", list->arr[i]);
//   }
//
//   printf("Len: %d\n", list->len);
// }
//
int main() {
  // List *list = (List *)malloc(sizeof(List));
  //
  // append(list, 1);
  // append(list, 2);
  // append(list, 3);
  // append(list, 4);
  //
  // insert(list, 1, 5);
  // print_list(list);

  int n = 10;

  int *p = &n;
  int **y = &p;

  printf("Value of n: %i\n", **y);
  return 0;
}
