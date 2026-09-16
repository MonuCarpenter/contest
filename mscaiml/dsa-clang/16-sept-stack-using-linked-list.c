// Topic: Implement stack using linked list
// CreatedAt: 16 Sept 2026
// Author: Monu C.

#include <stdio.h>
#include <stdlib.h>

typedef struct N {
  int val;
  struct N *next;
} Node;

void push(Node **head, int val) {
  Node *new_node = (Node *)malloc(sizeof(Node));
  new_node->val = val;

  new_node->next = *head;
  *head = new_node;
}

int pop(Node **head) {
  Node *temp = *head;
  *head = (*head)->next;

  return temp->val;
}
void print_stack(Node *head) {
  Node *current = head;

  printf("\nPrinting the stack\n");
  printf("-------------------\n");
  while (current->next != NULL) {
    printf("%d \n", current->val);
    current = current->next;
  }
  printf("----------------\n");
}

int main() {
  Node *head = (Node *)malloc(sizeof(Node));

  print_stack(head);

  printf("\n adding 2 ");
  push(&head, 2);
  printf("\n head: %d ", head->val);
  push(&head, 3);
  printf("\n head: %d ", head->val);
  push(&head, 12);
  printf("\n head: %d \n\n", head->val);

  print_stack(head);

  printf("\n popped up: \n %d\n", pop(&head));
  printf("\n popped up: \n %d\n", pop(&head));

  print_stack(head);
  return 0;
}
