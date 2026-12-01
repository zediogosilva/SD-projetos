/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data.h"
#include "list.h"
#include "list-private.h"

/*
 * Cria uma nova lista vazia
 */

struct list_t *list_create() {
    struct list_t *list = (struct list_t *) malloc (sizeof(struct list_t));
    if(list == NULL){
        return NULL;
    }
    list->head = NULL;
    list->size = 0;
    return list;
}

/*
 * Destrói a lista destruindo todos os carros pertencentes
 */

int list_destroy(struct list_t *list) {
    if(list == NULL) return -1;

    struct car_t *current = list->head;
    while (current != NULL) {
        struct car_t *next = current->next;
        data_destroy(current->data);
        free(current);
        current = next;
    }
    free(list);
    return 0;
}

/*
 * Adiciona um carro ao final da lista
 */

int list_add(struct list_t *list, struct data_t *car) {
    if (list == NULL || car == NULL) return -1;

    struct car_t *new_node = (struct car_t *) malloc(sizeof(struct car_t));
    if (new_node == NULL) return -1;

    new_node->data = data_dup(car);
    if (new_node->data == NULL) {
        free(new_node);
        return -1;
    }
    new_node->next = NULL;

    if (list->head == NULL) {
        list->head = new_node;
    } else {
        struct car_t *current = list->head;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = new_node;
    }
    list->size++;
    return 0;
}


/*
 * Remove o primeiro carro de uma lista pelo modelo
 */

int list_remove_by_model(struct list_t *list, const char *modelo) {
    if (list == NULL || modelo == NULL) {
        return -1;
    }
    
    struct car_t *current = list->head;
    struct car_t *previous = NULL;
    
    while (current != NULL) {
        if (current->data != NULL && current->data->modelo != NULL && 
            strcmp(current->data->modelo, modelo) == 0) {
            
            if (previous == NULL) {
                list->head = current->next;
            } else {
                previous->next = current->next;
            }
            
            data_destroy(current->data);
            free(current);
            list->size--;
            return 0; 
        }
        
        previous = current;
        current = current->next;
    }
    
    return 1; 
} 


/* 
 * Devolve o primeiro carro de certa marca numa lista
 */

struct data_t *list_get_by_marca(struct list_t *list, enum marca_t marca) {
    if (list == NULL) {
        return NULL;
    }
    
    struct car_t *current = list->head;
    
    while (current != NULL) {
        if (current->data != NULL && current->data->marca == marca) {
            return current->data;
        }
        current = current->next;
    }
    
    return NULL;
}


/* 
 * Devolve uma lista dos carros de um certo ano de determinada lista
 */

struct data_t **list_get_by_year(struct list_t *list, int ano) {
    if (list == NULL) {
        return NULL;
    }
    
    int count = 0;
    struct car_t *current = list->head;
    
    while (current != NULL) {
        if (current->data != NULL && current->data->ano == ano) {
            count++;
        }
        current = current->next;
    }
    
    if (count == 0) {
        return NULL;
    }
    
    struct data_t **result = (struct data_t **)malloc((count + 1) * sizeof(struct data_t *));
    if (result == NULL) {
        return NULL;
    }
    
    int index = 0;
    current = list->head;
    
    while (current != NULL) {
        if (current->data != NULL && current->data->ano == ano) {
            result[index++] = current->data;
        }
        current = current->next;
    }
    
    result[count] = NULL;
    
    return result;
}


/* 
 * Ordena uma lista de carros por ano de fabrico (crescente)
 */

int list_order_by_year(struct list_t *list) {
    if (list == NULL || list->head == NULL || list->size < 1) {
        return -1;
    }
    if(list->size == 1) return 0;
    
    int swapped;
    struct car_t *ptr1;
    struct car_t *lptr = NULL;
    
    do {
        swapped = 0;
        ptr1 = list->head;
        
        while (ptr1->next != lptr) {
            if (ptr1->data != NULL && ptr1->next->data != NULL &&
                ptr1->data->ano > ptr1->next->data->ano) {
                
                struct data_t *temp = ptr1->data;
                ptr1->data = ptr1->next->data;
                ptr1->next->data = temp;
                swapped = 1;
            }
            ptr1 = ptr1->next;
        }
        lptr = ptr1;
    } while (swapped);
    
    return 0;
}

/*
 * Devolve o número de carros numa lista
 */

int list_size(struct list_t *list) {
    if (list == NULL) {
        return -1;
    }
    return list->size;
}

/* 
 * Devolve uma lista com os modelos dos carros de uma lista
 */

char **list_get_model_list(struct list_t *list) {
    if (list == NULL) {
        return NULL;
    }
    
    char **models = (char **)malloc((list->size + 1) * sizeof(char *));
    if (models == NULL) {
        return NULL;
    }
    
    struct car_t *current = list->head;
    int index = 0;
    
    while (current != NULL) {
        if (current->data != NULL && current->data->modelo != NULL) {
            
            models[index] = (char *)malloc(strlen(current->data->modelo) + 1);
            if (models[index] == NULL) { 
                list_free_model_list(models);
                return NULL;
            }
            strcpy(models[index], current->data->modelo);
            index++;
        }
        current = current->next;
    }
    
    models[index] = NULL;
    
    return models;
}


/* 
 * Liberta a memória ocupada por uma lista de modelos
 */

int list_free_model_list(char **models) {
    if (models == NULL) {
        return -1;
    }
    
    for (int i = 0; models[i] != NULL; i++) {
        free(models[i]);
    }
    
    free(models);
    
    return 0;
}

/* 
 * Devolve um array de ponteiros para TODOS os carros.
 */
struct data_t **list_get_all(struct list_t *list) {
    if (list == NULL || list -> size == 0) return NULL;

    struct data_t **result = (struct data_t **)malloc((list->size + 1) * sizeof(struct data_t *));
    if (result == NULL) return NULL;

    struct car_t *current = list->head;
    int index = 0;

    while (current != NULL) {
        result[index++] = current->data;
        current = current->next;
    }
    result[index] = NULL;
    return result;
}   

