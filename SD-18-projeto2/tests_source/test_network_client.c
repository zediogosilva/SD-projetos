#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "network_client.h"
#include "sdmessage.pb-c.h"

struct rlist_t {
    char *server_address;
    int server_port;
    int sockfd;
};

int main() {
    struct rlist_t rlist;
    rlist.server_address = strdup("127.0.0.1");
    rlist.server_port = 1024;
    rlist.sockfd = -1;

    printf("Testando network_connect...\n");
    if (network_connect(&rlist) != 0) {
        printf("Erro ao conectar ao servidor!\n");
        free(rlist.server_address);
        return 1;
    }
    printf("Ligação estabelecida!\n");

    // Testa OP_ADD
    printf("\nTestando OP_ADD...\n");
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
    MessageT *resp_add = network_send_receive(&rlist, &msg_add);
    if (resp_add)
        printf("Resposta OP_ADD: OPCODE=%d, result=%d\n", resp_add->opcode, resp_add->result);
    else
        printf("Erro OP_ADD\n");
    message_t__free_unpacked(resp_add, NULL);
    free(msg_add.data->modelo);
    free(msg_add.data);

    // Testa OP_SIZE
    printf("\nTestando OP_SIZE...\n");
    MessageT msg_size = MESSAGE_T__INIT;
    msg_size.opcode = MESSAGE_T__OPCODE__OP_SIZE;
    msg_size.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    MessageT *resp_size = network_send_receive(&rlist, &msg_size);
    if (resp_size)
        printf("Resposta OP_SIZE: OPCODE=%d, result=%d\n", resp_size->opcode, resp_size->result);
    else
        printf("Erro OP_SIZE\n");
    message_t__free_unpacked(resp_size, NULL);

    // Testa OP_GET (por marca)
    printf("\nTestando OP_GET...\n");
    MessageT msg_get = MESSAGE_T__INIT;
    msg_get.opcode = MESSAGE_T__OPCODE__OP_GET;
    msg_get.c_type = MESSAGE_T__C_TYPE__CT_MARCA;
    msg_get.result = 0; // Marca 0
    MessageT *resp_get = network_send_receive(&rlist, &msg_get);
    if (resp_get && resp_get->data)
        printf("Resposta OP_GET: modelo=%s, ano=%d\n", resp_get->data->modelo, resp_get->data->ano);
    else
        printf("Erro OP_GET ou carro não encontrado\n");
    message_t__free_unpacked(resp_get, NULL);

    // Testa OP_GETLISTBYTEAR (por ano)
    printf("\nTestando OP_GETLISTBYTEAR...\n");
    MessageT msg_getlist = MESSAGE_T__INIT;
    msg_getlist.opcode = MESSAGE_T__OPCODE__OP_GETLISTBYTEAR;
    msg_getlist.c_type = MESSAGE_T__C_TYPE__CT_YEAR;
    msg_getlist.result = 2003; // Ano
    MessageT *resp_getlist = network_send_receive(&rlist, &msg_getlist);
    if (resp_getlist && resp_getlist->n_cars > 0) {
        for (size_t i = 0; i < resp_getlist->n_cars; i++) {
            Data *d = resp_getlist->cars[i];
            printf("Carro %zu: modelo=%s, ano=%d\n", i, d->modelo, d->ano);
        }
    } else {
        printf("Nenhum carro encontrado para o ano\n");
    }
    message_t__free_unpacked(resp_getlist, NULL);

    // Testa OP_ORDER (lista ordenada)
    printf("\nTestando OP_ORDER...\n");
    MessageT msg_order = MESSAGE_T__INIT;
    msg_order.opcode = MESSAGE_T__OPCODE__OP_ORDER;
    msg_order.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    MessageT *resp_order = network_send_receive(&rlist, &msg_order);
    if (resp_order && resp_order->n_cars > 0) {
        for (size_t i = 0; i < resp_order->n_cars; i++) {
            Data *d = resp_order->cars[i];
            printf("Carro ordenado %zu: modelo=%s, ano=%d\n", i, d->modelo, d->ano);
        }
    } else {
        printf("Nenhum carro ordenado encontrado\n");
    }
    message_t__free_unpacked(resp_order, NULL);

    // Testa OP_GETMODELS (lista de modelos)
    printf("\nTestando OP_GETMODELS...\n");
    MessageT msg_models = MESSAGE_T__INIT;
    msg_models.opcode = MESSAGE_T__OPCODE__OP_GETMODELS;
    msg_models.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    MessageT *resp_models = network_send_receive(&rlist, &msg_models);
    if (resp_models && resp_models->n_models > 0) {
        for (size_t i = 0; i < resp_models->n_models; i++) {
            printf("Modelo %zu: %s\n", i, resp_models->models[i]);
        }
    } else {
        printf("Nenhum modelo encontrado\n");
    }
    message_t__free_unpacked(resp_models, NULL);

    // Testa OP_DEL (remover carro)
    printf("\nTestando OP_DEL...\n");
    MessageT msg_del = MESSAGE_T__INIT;
    msg_del.opcode = MESSAGE_T__OPCODE__OP_DEL;
    msg_del.c_type = MESSAGE_T__C_TYPE__CT_MODEL;
    msg_del.n_models = 1;
    msg_del.models = malloc(sizeof(char*));
    msg_del.models[0] = strdup("mito");
    MessageT *resp_del = network_send_receive(&rlist, &msg_del);
    if (resp_del)
        printf("Resposta OP_DEL: OPCODE=%d, result=%d\n", resp_del->opcode, resp_del->result);
    else
        printf("Erro OP_DEL\n");
    message_t__free_unpacked(resp_del, NULL);
    free(msg_del.models[0]);
    free(msg_del.models);

    printf("\nTestando network_close...\n");
    if (network_close(&rlist) != 0) {
        printf("Erro ao fechar ligação!\n");
    } else {
        printf("Ligação fechada com sucesso!\n");
    }

    free(rlist.server_address);
    return 0;
}