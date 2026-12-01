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

/*
 * Cria um novo carro recebendo os seus atributos
 */

struct data_t *data_create(int ano, float preco, enum marca_t marca, const char *modelo, enum combustivel_t combustivel) {
    if (modelo == NULL) {
        return NULL;
    }

    struct data_t *data = (struct data_t *)malloc(sizeof(struct data_t));
    if (data == NULL) {
        return NULL;
    }

    data->modelo = (char *)malloc(strlen(modelo) + 1);
    if (data->modelo == NULL) {
        free(data);
        return NULL;
    }
    strcpy(data->modelo, modelo);

    data->ano = ano;
    data->preco = preco;
    data->marca = marca;
    data->combustivel = combustivel;

    return data;
}

/*
 * Destrói um carro removendo os dados associados
 */

int data_destroy(struct data_t *data) {
    if (data == NULL) {
        return -1;
    }
    if (data->modelo != NULL) {
        free(data->modelo);
    }
    free(data);
    return 0;
}

/*
 * Duplica um carro criando uma nova estrutura com os mesmos dados
 */

struct data_t *data_dup(struct data_t *data) {
    if (data == NULL || data->modelo == NULL) {
        return NULL;
    }

    struct data_t *new_data = (struct data_t *)malloc(sizeof(struct data_t));
    if (new_data == NULL) {
        return NULL;
    }

    new_data->modelo = (char *)malloc(strlen(data->modelo) + 1);
    if (new_data->modelo == NULL) {
        free(new_data);
        return NULL;
    }
    strcpy(new_data->modelo, data->modelo);

    new_data->ano = data->ano;
    new_data->preco = data->preco;
    new_data->marca = data->marca;
    new_data->combustivel = data->combustivel;

    return new_data;
}

/*
 * Substitui os dados de um carro pelos novos dados recebidos
 */

int data_replace(struct data_t *data, int ano, float preco, enum marca_t marca, const char *modelo, enum combustivel_t combustivel) {
    if (data == NULL || modelo == NULL) {
        return -1;
    }

    if (data->modelo != NULL) {
        free(data->modelo);
    }

    data->modelo = (char *)malloc(strlen(modelo) + 1);
    if (data->modelo == NULL) {
        return -1;
    }
    strcpy(data->modelo, modelo);

    data->ano = ano;
    data->preco = preco;
    data->marca = marca;
    data->combustivel = combustivel;

    return 0;
}