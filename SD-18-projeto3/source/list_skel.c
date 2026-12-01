/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list_skel.h"
#include "sdmessage.pb-c.h"

/* 
 * Inicializa o skeleton da lista.
 */
struct list_t *list_skel_init() {
    struct list_t *list = list_create();
    if (list == NULL) {
        fprintf(stderr, "Erro: não foi possível criar a lista\n");
        return NULL;
    }
    return list;
}

/* 
 * Liberta toda a memória ocupada pela lista.
 */
int list_skel_destroy(struct list_t *list) {
    if(list == NULL) return -1;
    return list_destroy(list);
}

/* 
 * Executa na lista a operação indicada pelo opcode contido em msg.
 */
int invoke(MessageT *msg, struct list_t *list) {
    if (msg == NULL || list == NULL) return -1;

    switch (msg->opcode) {
        case MESSAGE_T__OPCODE__OP_ADD:
            // add <data>
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_DATA || msg->data == NULL) return -1;
            {
                struct data_t car;
                car.modelo = msg->data->modelo;
                car.ano = msg->data->ano;
                car.preco = msg->data->preco;
                car.marca = msg->data->marca;
                car.combustivel = msg->data->combustivel;
                int res = list_add(list, &car);
                msg->opcode = MESSAGE_T__OPCODE__OP_ADD + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_NONE;
                msg->result = res;
            }
            break;

        case MESSAGE_T__OPCODE__OP_GET:
            // get_by_marca <marca>
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_MARCA) return -1;
            {
                struct data_t *car = list_get_by_marca(list, msg->result);
                msg->opcode = MESSAGE_T__OPCODE__OP_GET + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_RESULT;
                if (car) {
                    msg->data = malloc(sizeof(Data));
                    data__init(msg->data);
                    msg->data->modelo = strdup(car->modelo);
                    msg->data->ano = car->ano;
                    msg->data->preco = car->preco;
                    msg->data->marca = car->marca;
                    msg->data->combustivel = car->combustivel;
                } else {
                    msg->data = NULL;
                }
            }
            break;

        case MESSAGE_T__OPCODE__OP_GETLISTBYTEAR:
            // get_by_year <year>
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_YEAR) return -1;
            {
                struct data_t **cars = list_get_by_year(list, msg->result);
                msg->opcode = MESSAGE_T__OPCODE__OP_GETLISTBYTEAR + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_YEAR;
                msg->n_cars = 0;
                if (cars) {
                    while (cars[msg->n_cars] != NULL) msg->n_cars++;
                    msg->cars = malloc(sizeof(Data*) * msg->n_cars);
                    for (int i = 0; i < msg->n_cars; i++) {
                        msg->cars[i] = malloc(sizeof(Data));
                        data__init(msg->cars[i]);
                        msg->cars[i]->modelo = strdup(cars[i]->modelo);
                        msg->cars[i]->ano = cars[i]->ano;
                        msg->cars[i]->preco = cars[i]->preco;
                        msg->cars[i]->marca = cars[i]->marca;
                        msg->cars[i]->combustivel = cars[i]->combustivel;
                    }
                    free(cars);
                } else {
                    msg->cars = NULL;
                }
            }
            break;

        case MESSAGE_T__OPCODE__OP_GETMODELS:
            // get_model_list
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_NONE) return -1;
            {
                char **models = list_get_model_list(list);
                msg->opcode = MESSAGE_T__OPCODE__OP_GETMODELS + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_MODEL;
                msg->n_models = 0;
                if (models) {
                    while (models[msg->n_models] != NULL) msg->n_models++;
                    msg->models = malloc(sizeof(char*) * msg->n_models);
                    for (int i = 0; i < msg->n_models; i++) {
                        msg->models[i] = strdup(models[i]);
                        free(models[i]);
                    }
                    free(models);
                } else {
                    msg->models = NULL;
                }
            }
            break;

        case MESSAGE_T__OPCODE__OP_ORDER:
            // get_list_ordered_by_year
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_NONE) return -1;
            {
                int res = list_order_by_year(list);
                msg->opcode = MESSAGE_T__OPCODE__OP_ORDER + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_LIST;
                msg->result = res;
                if (res == 0) {
                    struct data_t **cars = list_get_all(list);
                    msg->n_cars = 0;
                    if (cars) {
                        while (cars[msg->n_cars] != NULL) msg->n_cars++;
                        msg->cars = malloc(sizeof(Data*) * msg->n_cars);
                        for (int i = 0; i < msg->n_cars; i++) {
                            msg->cars[i] = malloc(sizeof(Data));
                            data__init(msg->cars[i]);
                            msg->cars[i]->modelo = strdup(cars[i]->modelo);
                            msg->cars[i]->ano = cars[i]->ano;
                            msg->cars[i]->preco = cars[i]->preco;
                            msg->cars[i]->marca = cars[i]->marca;
                            msg->cars[i]->combustivel = cars[i]->combustivel;
                        }
                        free(cars);
                    } else {
                        msg->cars = NULL;
                    }
                } else {
                    msg->n_cars = 0;
                    msg->cars = NULL;
                }
            }
            break;

        case MESSAGE_T__OPCODE__OP_DEL:
            // remove <model>
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_MODEL) {
                printf("ERRO: c_type != CT_MODEL\n");
                return -1;
            }
            const char *modelo = NULL;
            if (msg->data && msg->data->modelo) {
                modelo = msg->data->modelo;
            } else if (msg->n_models > 0 && msg->models && msg->models[0]) {
                modelo = msg->models[0];
            }
            if (modelo == NULL) {
                printf("ERRO: modelo não encontrado na mensagem\n");
                return -1;
            }
            int res = list_remove_by_model(list, modelo);
            msg->opcode = MESSAGE_T__OPCODE__OP_DEL + 1;
            msg->c_type = MESSAGE_T__C_TYPE__CT_NONE;
            msg->result = res;
            break;

        case MESSAGE_T__OPCODE__OP_SIZE:
            // size
            if (msg->c_type != MESSAGE_T__C_TYPE__CT_NONE) return -1;
            {
                int res = list_size(list);
                msg->opcode = MESSAGE_T__OPCODE__OP_SIZE + 1;
                msg->c_type = MESSAGE_T__C_TYPE__CT_RESULT;
                msg->result = res;
            }
            break;

        default:
            return -1;
    }
    return 0;
}