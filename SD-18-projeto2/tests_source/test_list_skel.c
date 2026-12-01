#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list_skel.h"
#include "data.h"
#include "sdmessage.pb-c.h"

void print_car(Data *d) {
    if (d)
        printf("Modelo: %s | Ano: %d | Preço: %.2f | Marca: %d | Combustível: %d\n",
            d->modelo, d->ano, d->preco, d->marca, d->combustivel);
    else
        printf("Carro: NULL\n");
}

int main() {
    // Teste: inicializar e destruir skeleton
    struct list_t *list = list_skel_init();
    printf("list_skel_init: %s\n", list ? "sucesso" : "erro");

    // Teste: invoke com msg NULL ou list NULL
    printf("invoke(NULL, list): %d\n", invoke(NULL, list));
    printf("invoke(msg, NULL): %d\n", invoke(&(MessageT){0}, NULL));

    // Teste: adicionar carro
    MessageT msg_add = MESSAGE_T__INIT;
    msg_add.opcode = MESSAGE_T__OPCODE__OP_ADD;
    msg_add.c_type = MESSAGE_T__C_TYPE__CT_DATA;
    msg_add.data = malloc(sizeof(Data));
    data__init(msg_add.data);
    msg_add.data->modelo = strdup("mito");
    msg_add.data->ano = 2003;
    msg_add.data->preco = 30000;
    msg_add.data->marca = 0;
    msg_add.data->combustivel = 1;
    int res_add = invoke(&msg_add, list);
    printf("invoke(OP_ADD): %d, result=%d\n", res_add, msg_add.result);
    free(msg_add.data->modelo);
    free(msg_add.data);

    // Teste: adicionar carro com dados inválidos
    MessageT msg_add_inv = MESSAGE_T__INIT;
    msg_add_inv.opcode = MESSAGE_T__OPCODE__OP_ADD;
    msg_add_inv.c_type = MESSAGE_T__C_TYPE__CT_DATA;
    msg_add_inv.data = NULL;
    int res_add_inv = invoke(&msg_add_inv, list);
    printf("invoke(OP_ADD com data NULL): %d\n", res_add_inv);

    // Teste: obter por marca
    MessageT msg_get = MESSAGE_T__INIT;
    msg_get.opcode = MESSAGE_T__OPCODE__OP_GET;
    msg_get.c_type = MESSAGE_T__C_TYPE__CT_MARCA;
    msg_get.result = 0; // Marca 0
    int res_get = invoke(&msg_get, list);
    printf("invoke(OP_GET): %d\n", res_get);
    print_car(msg_get.data);
    if (msg_get.data) {
        free(msg_get.data->modelo);
        free(msg_get.data);
    }

    // Teste: obter por ano
    MessageT msg_get_year = MESSAGE_T__INIT;
    msg_get_year.opcode = MESSAGE_T__OPCODE__OP_GETLISTBYTEAR;
    msg_get_year.c_type = MESSAGE_T__C_TYPE__CT_YEAR;
    msg_get_year.result = 2003;
    int res_get_year = invoke(&msg_get_year, list);
    printf("invoke(OP_GETLISTBYTEAR): %d, n_cars=%zu\n", res_get_year, msg_get_year.n_cars);
    for (int i = 0; i < msg_get_year.n_cars; i++) {
        print_car(msg_get_year.cars[i]);
        free(msg_get_year.cars[i]->modelo);
        free(msg_get_year.cars[i]);
    }
    free(msg_get_year.cars);

    // Teste: obter lista de modelos
    MessageT msg_models = MESSAGE_T__INIT;
    msg_models.opcode = MESSAGE_T__OPCODE__OP_GETMODELS;
    msg_models.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    int res_models = invoke(&msg_models, list);
    printf("invoke(OP_GETMODELS): %d, n_models=%zu\n", res_models, msg_models.n_models);
    for (int i = 0; i < msg_models.n_models; i++) {
        printf("Modelo: %s\n", msg_models.models[i]);
        free(msg_models.models[i]);
    }
    free(msg_models.models);

    // Teste: ordenar lista
    MessageT msg_order = MESSAGE_T__INIT;
    msg_order.opcode = MESSAGE_T__OPCODE__OP_ORDER;
    msg_order.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    int res_order = invoke(&msg_order, list);
    printf("invoke(OP_ORDER): %d, n_cars=%zu\n", res_order, msg_order.n_cars);
    for (int i = 0; i < msg_order.n_cars; i++) {
        print_car(msg_order.cars[i]);
        free(msg_order.cars[i]->modelo);
        free(msg_order.cars[i]);
    }
    free(msg_order.cars);

    // Teste: remover carro
    MessageT msg_del = MESSAGE_T__INIT;
    msg_del.opcode = MESSAGE_T__OPCODE__OP_DEL;
    msg_del.c_type = MESSAGE_T__C_TYPE__CT_MODEL;
    msg_del.n_models = 1;
    msg_del.models = malloc(sizeof(char*));
    msg_del.models[0] = strdup("mito");
    int res_del = invoke(&msg_del, list);
    printf("invoke(OP_DEL): %d, result=%d\n", res_del, msg_del.result);
    free(msg_del.models[0]);
    free(msg_del.models);

    // Teste: tamanho da lista
    MessageT msg_size = MESSAGE_T__INIT;
    msg_size.opcode = MESSAGE_T__OPCODE__OP_SIZE;
    msg_size.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    int res_size = invoke(&msg_size, list);
    printf("invoke(OP_SIZE): %d, result=%d\n", res_size, msg_size.result);

    // Teste: comando inválido
    MessageT msg_inv = MESSAGE_T__INIT;
    msg_inv.opcode = 999;
    int res_inv = invoke(&msg_inv, list);
    printf("invoke(OPCODE inválido): %d\n", res_inv);

    // Teste: destruir skeleton
    printf("list_skel_destroy: %d\n", list_skel_destroy(list));

    return 0;
}