/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include "serialization.h"
#include "data.h"
#include "list.h"
#include "list-private.h"

/* 
 * Serializa um carro para um buffer
 */
int car_to_buffer(struct data_t *car, char **car_buf) {
     if (!car || !car_buf || !car->modelo) return -1;

    int modelo_len = strlen(car->modelo) + 1;
    int total_size = sizeof(int) + sizeof(float) + sizeof(enum marca_t) + sizeof(int) + modelo_len + sizeof(enum combustivel_t);
    int modelo_len_net = htonl(modelo_len);
    int ano_net = htonl(car->ano);

    *car_buf = malloc(total_size);
    if (!*car_buf) return -1;

    char *ptr = *car_buf;

    // ano
    memcpy(ptr, &ano_net, sizeof(int));
    ptr += sizeof(int);

    // preco
    memcpy(ptr, &car->preco, sizeof(float));
    ptr += sizeof(float);

    // marca
    memcpy(ptr, &car->marca, sizeof(enum marca_t));
    ptr += sizeof(enum marca_t);

    // tamanho do modelo
    memcpy(ptr, &modelo_len_net, sizeof(int));
    ptr += sizeof(int);

    // modelo (string)
    memcpy(ptr, car->modelo, modelo_len);
    ptr += modelo_len;

    // combustivel
    memcpy(ptr, &car->combustivel, sizeof(enum combustivel_t));
    ptr += sizeof(enum combustivel_t);

    return total_size;
}

/* 
 * Desserializa um buffer para um carro
 */
struct data_t *buffer_to_car(char *car_buf) {
    if (!car_buf) return NULL;

    struct data_t *car = malloc(sizeof(struct data_t));
    if (!car) return NULL;

    char *ptr = car_buf;

    // ano
    int ano_net;
    memcpy(&ano_net, ptr, sizeof(int));
    car->ano = ntohl(ano_net);
    ptr += sizeof(int);

    // preco
    memcpy(&car->preco, ptr, sizeof(float));
    ptr += sizeof(float);

    // marca
    memcpy(&car->marca, ptr, sizeof(enum marca_t));
    ptr += sizeof(enum marca_t);

    // tamanho do modelo
    int modelo_len_net;
    memcpy(&modelo_len_net, ptr, sizeof(int));
    int modelo_len = ntohl(modelo_len_net);
    ptr += sizeof(int);

    // modelo (string)
    car->modelo = malloc(modelo_len);
    if (!car->modelo) {
        free(car);
        return NULL;
    }
    memcpy(car->modelo, ptr, modelo_len);
    ptr += modelo_len;

    // combustivel
    memcpy(&car->combustivel, ptr, sizeof(enum combustivel_t));
    ptr += sizeof(enum combustivel_t);

    return car;
}

/* 
 * Serializa uma lista de carros para um buffer
 */
int car_list_to_buffer(struct list_t *list, char **list_buf) {
    if(!list || !list_buf) return -1;

    int n = list_size(list);
    if(n < 0) return -1;

    //Calcula o tamanho total necessário
    int total_size = sizeof(int);
    struct car_t *node = list->head;
    char **car_buffers = malloc(n * sizeof(char *));
    int *car_sizes = malloc(n * sizeof(int));
    if (!car_buffers || !car_sizes) {
        free(car_buffers);
        free(car_sizes);
        return -1;
    }

    // Serializa cada carro individualmente
    int i = 0;
    while (node) {
        car_sizes[i] = car_to_buffer(node->data, &car_buffers[i]);
        if (car_sizes[i] < 0) {
            for (int j = 0; j < i; j++) 
                free(car_buffers[j]);
            free(car_buffers);
            free(car_sizes);
            return -1;
        }
        total_size += car_sizes[i];
        node = node->next;
        i++;
    }
    //Aloca o buffer final
    *list_buf = malloc(total_size);
    if(!*list_buf) {
        for (int j = 0; j < n; j++) 
            free(car_buffers[j]);
        free(car_buffers);
        free(car_sizes);
        return -1;
    }

    char *ptr = *list_buf;
    int n_net = htonl(n);
    memcpy(ptr, &n_net, sizeof(int));
    ptr += sizeof(int);

    // Copia cada carro para o buffer final
    for (i = 0; i < n; i++) {
        memcpy(ptr, car_buffers[i], car_sizes[i]);
        ptr += car_sizes[i];
        free(car_buffers[i]);
    }

    free(car_buffers);
    free(car_sizes);

    return total_size;
}

/* 
 * Desserializa um buffer para uma lista de carros.
 */
struct list_t *buffer_to_car_list(char *list_buf) {
    if(!list_buf) return NULL;

    char *ptr = list_buf;
    int n_net;
    memcpy(&n_net, ptr, sizeof(int));
    int n = ntohl(n_net);
    ptr += sizeof(int);

    struct list_t *list = list_create();
    if(!list) return NULL;

    // Adiciona cada carro à lista
    for(int i = 0; i < n; i++) {
        struct data_t *car = buffer_to_car(ptr);
        if(!car) {
            list_destroy(list);
            return NULL;
        }
        if(list_add(list, car) < 0) {
            free(car->modelo);
            free(car);
            list_destroy(list);
            return NULL;
        }

        int modelo_len_net;
        char *temp_ptr = ptr + sizeof(int) + sizeof(float) + sizeof(enum marca_t);
        memcpy(&modelo_len_net, temp_ptr, sizeof(int));
        int modelo_len = ntohl(modelo_len_net);
        int car_size = sizeof(int) + sizeof(float) + sizeof(enum marca_t) + sizeof(int) + modelo_len + sizeof(enum combustivel_t);
        ptr += car_size;
    }

    return list;
}
