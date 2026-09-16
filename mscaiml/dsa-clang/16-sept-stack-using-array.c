// Topic: Implementing stack using array
// CreatedAt: 16 Sept 2026
// Author: Monu C.
//

#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int len;
  int arr[1000];
} Stack;

typedef long long i64;

// insert element at the end of the stack
// [1,(2)]
void push(Stack *st, int val) { st->arr[st->len++] = val; };

// return and remove the last element of the stack
int pop(Stack *st) { return st->arr[--st->len]; };

// return the last element of the stack;
int peek(Stack *st) { return st->arr[st->len - 1]; };

// print stack;
void print_stack(Stack *st) {
  for (int i = 0; i < st->len; i++) {
    printf("%d ", st->arr[i]);
  }
}
int main() {
  Stack *st = (Stack *)malloc(sizeof(Stack));
  st->len = 0;

  printf("Pushing an element to stack: 1 \n");
  push(st, 1);
  push(st, 2);
  push(st, 3);

  print_stack(st);

  printf("\n Printking thelast element using the peek method: \n");
  printf("%d", peek(st));

  printf("\n Removing the last element of the stack \n");
  pop(st);

  print_stack(st);

  return 0;
}
