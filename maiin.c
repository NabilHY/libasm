#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct s_list
{
    void            *data;
    struct s_list   *next;
} t_list;

/* Your NASM function */
unsigned int ft_list_size(t_list *begin_list);
void ft_list_push_front(t_list **begin_list, void *data);
void ft_list_sort(t_list **begin_list, int (*cmp)());
int ft_strcmp(const char *s1, const char *s2);

// put it in a node
// insert it in the front

// void ft_list_push_front(t_list **begin_list, void *data) {
//   if (!begin_list)
//     return;
//
//   t_list *first_node = *begin_list;
//
//   t_list *new_head = malloc(sizeof(t_list));
//   new_head->data = data;
//   new_head->next = first_node;
//
//   *begin_list = new_head;
// }

void free_node(void *ptr)
{
    (void)ptr; /* data is a string literal — nothing to free */
}

void ft_list_remove_if(t_list **bl,
                       void *data_ref,
                       int (*cmp)(),
                       void (*free_fct)(void *));
// if (!bl)
//     return;
//
//   t_list *node = *bl;
//
//   if (!node)
//     return;
//
//   t_list *prev = NULL;
//   t_list *next = node->next;
//
//   void *cur_data;
//   while (node) {
//     cur_data = node->data;
//     next = node->next;
//     int comparison = cmp(cur_data, data_ref);
//     if (!comparison) {
//       if (prev == NULL) 
//         *bl = node->next;
//       else
//         prev->next = node->next;
//       free_fct(cur_data);
//       free(node);
//       node = next;
//       continue;
//     }
//     prev = node;
    // node = node->next;
  // }
// }


// (*cmp)(list_ptr->data, list_other_ptr->data);

void ft_list_sort(t_list **begin_list, int (*cmp)());
//   if (!begin_list)
//     return;
//   if (!*begin_list)
//     return;
//   int swapped = 1;
//   int res;
//   t_list *current;
//   t_list *next;
//   void *tmp;
//
//   while (swapped) {
//     swapped = 0;
//     current = *begin_list;
//
//     while (current->next) {
//       next = current->next;
//       res = cmp(current->data, next->data);
//       if (res > 0) {
//         tmp = current->data;
//         current->data = next->data;
//         next->data = tmp;
//         swapped = 1;
//       }
//       current = current->next;
//     }
//   }
// }


int main(void)
{
    t_list node1 = { .data = "Hello", .next = NULL };
    t_list node2 = { .data = "World", .next = NULL };
    t_list node3 = { .data = "Libasm", .next = NULL };

    /* Connect the nodes */
    node1.next = &node2;
    node2.next = &node3;

    t_list *head = &node1;

    printf("=== ft_list_size ===\n");

    printf("Empty list: %u (expected 0)\n",
           ft_list_size(NULL));

    printf("One node:   %u (expected 1)\n",
           ft_list_size(&node3));

    printf("Two nodes:  %u (expected 2)\n",
           ft_list_size(&node2));

    printf("Three nodes:%u (expected 3)\n",
           ft_list_size(head));

    /* === ft_list_push_front tests === */

    printf("\n=== ft_list_push_front ===\n");
    t_list *list = NULL;

    ft_list_push_front(&list, "First");
    printf("After first push:  size = %u (expected 1)\n",
          ft_list_size(list));

    ft_list_push_front(&list, "Second");
    printf("After second push: size = %u (expected 2)\n",
          ft_list_size(list));

    ft_list_push_front(&list, "Third");
    printf("After third push:  size = %u (expected 3)\n",
          ft_list_size(list));

    /* Verify the order: newest node must be first */
    t_list *current = list;

    while (current != NULL)
    {
        printf("Node data: %s\n", (char *)current->data);
        current = current->next;
    }

    /* Free the allocated nodes */
    while (list != NULL)
    { t_list *next = list->next;
        free(list);
        list = next;
    }

    /* === ft_list_remove_if tests === */

    printf("\n=== ft_list_remove_if ===\n");

    /*
     * ft_strcmp returns 0 when strings are equal — exactly what
     * ft_list_remove_if expects from its comparator.
     */

    /* Build: [Apple] -> [Banana] -> [Apple] -> [Cherry] */
    t_list *rlist = NULL;
    ft_list_push_front(&rlist, strdup("Cherry"));   /* pushed last → tail   */
    ft_list_push_front(&rlist, strdup("Apple"));    /* middle              */
    ft_list_push_front(&rlist, strdup("Banana"));   /* second              */
    ft_list_push_front(&rlist, strdup("Apple"));    /* head                */

    printf("Before removal (size %u, expected 4):\n", ft_list_size(rlist));
    for (t_list *n = rlist; n; n = n->next)
        printf("  %s\n", (char *)n->data);

    /* Remove all "Apple" nodes */
    ft_list_remove_if(&rlist, "Apple", ft_strcmp, free);

    printf("After removing \"Apple\" (size %u, expected 2):\n", ft_list_size(rlist));
    for (t_list *n = rlist; n; n = n->next)
        printf("  %s\n", (char *)n->data);

    /* Remove a value that is not in the list — list must stay the same */
    ft_list_remove_if(&rlist, "Mango", ft_strcmp, free);
    printf("After removing \"Mango\" (size %u, expected 2):\n", ft_list_size(rlist));

    /* Remove the last remaining items */
    ft_list_remove_if(&rlist, "Banana", ft_strcmp, free);
    ft_list_remove_if(&rlist, "Cherry", ft_strcmp, free);
    printf("After removing all (size %u, expected 0, head %s):\n",
           ft_list_size(rlist), rlist == NULL ? "NULL" : "NOT NULL");

    /* === ft_list_sort tests === */

    printf("\n=== ft_list_sort ===\n");

    /* Build: [Cherry] -> [Apple] -> [Date] -> [Banana] */
    t_list *slist = NULL;
    ft_list_push_front(&slist, "Banana");
    ft_list_push_front(&slist, "Date");
    ft_list_push_front(&slist, "Apple");
    ft_list_push_front(&slist, "Cherry");

    printf("Before sort (size %u):\n", ft_list_size(slist));
    for (t_list *n = slist; n; n = n->next)
        printf("  %s\n", (char *)n->data);

    ft_list_sort(&slist, ft_strcmp);

    printf("After sort (expected Apple, Banana, Cherry, Date):\n");
    for (t_list *n = slist; n; n = n->next)
        printf("  %s\n", (char *)n->data);

    while (slist != NULL)
    {
        t_list *next = slist->next;
        free(slist);
        slist = next;
    }

    return 0;
}
