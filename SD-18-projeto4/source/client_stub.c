/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "client_stub.h"
#include "client_stub-private.h"
#include "network_client.h"
#include "sdmessage.pb-c.h"

/* 
 * Estabelece a conexão entre o cliente e o servidor.
 */
struct rlist_t *rlist_connect(char *address_port) {
    if (address_port == NULL) return NULL;
    
    struct rlist_t *rlist = malloc(sizeof(struct rlist_t));
    if (rlist == NULL) return NULL;

    // Faz a separação do address_port recebido
    char *sep = strchr(address_port, ':');
    if (sep == NULL) {
        free(rlist);
        return NULL;
    }
    size_t addr_len = sep - address_port;
    rlist->server_address = strndup(address_port, addr_len);
    rlist->server_port = atoi(sep + 1);
    rlist->sockfd = -1;
    pthread_mutex_init(&rlist->mutex, NULL);

    // Estabelece a conexão com o servidor
    if (network_connect(rlist) != 0) {
        free(rlist->server_address);
        free(rlist);
        return NULL;
    }
    return rlist;
}

/* 
 * Termina a conexão entre o cliente e o servidor.
 */
int rlist_disconnect(struct rlist_t *rlist){
    if (rlist == NULL) return -1;

    if (rlist->sockfd >= 0) {
        close(rlist->sockfd);
        rlist->sockfd = -1;
    }
    pthread_mutex_destroy(&rlist->mutex);

    if (rlist->server_address) {
        free(rlist->server_address);
        rlist->server_address = NULL;
    }

    free(rlist);
    return 0;
}

/* 
 * Adiciona um novo carro à lista remota.
 */
int rlist_add(struct rlist_t *rlist, struct data_t *car) {
     if (rlist == NULL || car == NULL) return -1;

    // Cria a mensagem de pedido OP_ADD CT_DATA
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_ADD;
    msg.c_type = MESSAGE_T__C_TYPE__CT_DATA;

    // Preenche os dados do carro a adicionar
    Data data = DATA__INIT;
    data.ano = car->ano;
    data.preco = car->preco;
    data.marca = car->marca;
    data.modelo = car->modelo;
    data.combustivel = car->combustivel;
    msg.data = &data;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return -1;

    // Verifica a mensagem sobre a adição do carro
    int result = (resp->opcode == MESSAGE_T__OPCODE__OP_ADD + 1 && resp->c_type == MESSAGE_T__C_TYPE__CT_NONE) ? resp->result : -1;
    message_t__free_unpacked(resp, NULL);
    return result;
}

/* 
 * Remove da lista remota o primeiro carro que corresponda ao modelo indicado.
 */
int rlist_remove_by_model(struct rlist_t *rlist, const char *modelo) {
    if (rlist == NULL || modelo == NULL) return -1;
    
    // Cria a mensagem de pedido OP_DEL CT_MODEL
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_DEL;
    msg.c_type = MESSAGE_T__C_TYPE__CT_MODEL;
    char *models[1];
    models[0] = (char *)modelo;
    msg.models = models;
    msg.n_models = 1;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return -1;

    // Verifica a mensagem sobre a remoção de carros
    int result = (resp->opcode == MESSAGE_T__OPCODE__OP_DEL + 1 && resp->c_type == MESSAGE_T__C_TYPE__CT_NONE) ? resp->result : -1;
    message_t__free_unpacked(resp, NULL);
    return result;
}

/* 
 * Obtém o primeiro carro que corresponda à marca indicada.
 */
struct data_t *rlist_get_by_marca(struct rlist_t *rlist, enum marca_t marca) {
    if (rlist == NULL) return NULL;

    // Cria a mensagem de pedido OP_GET CT_MARCA
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_GET;
    msg.c_type = MESSAGE_T__C_TYPE__CT_MARCA;
    msg.result = marca;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return NULL;

    // Verifica a mensagem sobre a obtenção do carro de uma certa marca
    if (resp->opcode != MESSAGE_T__OPCODE__OP_GET + 1 || 
        resp->c_type != MESSAGE_T__C_TYPE__CT_RESULT ||
        resp->data == NULL) { 
        message_t__free_unpacked(resp, NULL);
        return NULL;
    }
    // Preenche os dados do carro recebido
    struct data_t *car = data_create(
        resp->data->ano,
        resp->data->preco,
        resp->data->marca,
        resp->data->modelo,
        resp->data->combustivel);
    
    message_t__free_unpacked(resp, NULL);
    return car;
}

/* 
 * Obtém um array de ponteiros para carros de um determinado ano.
 */
struct data_t **rlist_get_by_year(struct rlist_t *rlist, int ano) {
    if (rlist == NULL) return NULL;

    // Cria a mensagem de pedido OP_GETLISTBYTEAR CT_YEAR
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_GETLISTBYTEAR;
    msg.c_type = MESSAGE_T__C_TYPE__CT_YEAR;
    msg.result = ano;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if (resp == NULL) return NULL;

    // Verifica a mensagem sobre a obtenção da lista de carros de um certo ano
    if (resp->opcode != MESSAGE_T__OPCODE__OP_GETLISTBYTEAR + 1 || 
        resp->c_type != MESSAGE_T__C_TYPE__CT_YEAR || 
        resp->n_cars == 0) {
        message_t__free_unpacked(resp, NULL);
        return NULL;
    }
    int n = resp->n_cars;
    struct data_t **arr = calloc(n + 1, sizeof(struct data_t *));
    if (arr == NULL) {
        message_t__free_unpacked(resp, NULL);
        return NULL;
    }
    // Preenche o array de carros recebido
    for (int i = 0; i < n; i++) {
        Data *d = resp->cars[i];
        arr[i] = data_create(d->ano, d->preco, d->marca, d->modelo, d->combustivel);
    }
    arr[n] = NULL;
    message_t__free_unpacked(resp, NULL);
    return arr;
}

/* 
 * Ordena a lista remota de carros por ano de fabrico (crescente).
 */
int rlist_order_by_year(struct rlist_t *rlist) {
    if (rlist == NULL) return -1;

    // Cria a mensagem de pedido OP_ORDER CT_NONE
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_ORDER;
    msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return -1;

    // Verifica a mensagem sobre a ordenação da lista
    int result = (resp->opcode == MESSAGE_T__OPCODE__OP_ORDER + 1 && resp->c_type == MESSAGE_T__C_TYPE__CT_LIST) ? resp->result : -1;

    int n = resp->n_cars;
    if(result == 0 && n > 0 && resp->cars != NULL) {
        for (int i = 0; i < n; i++) {
            Data *d = resp->cars[i];
            printf("Modelo: %s\n Ano: %d\n Preço: %.2f\n Marca: %d\n Combustível: %d\n",
                d->modelo, d->ano, d->preco, d->marca, d->combustivel);
        }
    } else {
        printf("Nenhum carro encontrado.\n");
    }
    message_t__free_unpacked(resp, NULL);
    return result;
}

/* 
 * Retorna o número de carros na lista remota.
 */
int rlist_size(struct rlist_t *rlist) {
    if(rlist == NULL) return -1;

    // Cria a mensagem de pedido OP_SIZE CT_NONE
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_SIZE;
    msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return -1;

    // Verifica a mensagem sobre o numero de carros
    int result = (resp->opcode == MESSAGE_T__OPCODE__OP_SIZE + 1 && resp->c_type == MESSAGE_T__C_TYPE__CT_RESULT) ? resp->result : -1;
    message_t__free_unpacked(resp, NULL);
    return result;
}

/* 
 * Constrói um array de strings com os modelos dos carros na lista remota.
 */
char **rlist_get_model_list(struct rlist_t *rlist) {
    if(rlist == NULL) return NULL;

    // Cria a mensagem de pedido OP_GETMODELS CT_NONE
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_GETMODELS;   
    msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;

    // Envia a mensagem e recebe a resposta
    MessageT *resp = network_send_receive(rlist, &msg);
    if(resp == NULL) return NULL;

    // Verifica a mensagem sobre a obtenção da lista de modelos
    if (resp->opcode != MESSAGE_T__OPCODE__OP_GETMODELS + 1 || 
        resp->c_type != MESSAGE_T__C_TYPE__CT_MODEL || 
        resp->n_models == 0) {
        message_t__free_unpacked(resp, NULL);
        return NULL;
    }

    char **arr = calloc(resp->n_models + 1, sizeof(char *));
    if (arr == NULL) {
        message_t__free_unpacked(resp, NULL);
        return NULL;
    }
    // Preenche o array de carros recebido
    for (int i = 0; i < (int)resp->n_models; i++) {
        arr[i] = strdup(resp->models[i]);
    }

    arr[resp->n_models] = NULL;
    message_t__free_unpacked(resp, NULL);
    return arr;
}

/* 
 * Liberta a memória ocupada pelo array de modelos.
 */
int rlist_free_model_list(char **models) {
    if(models == NULL) return -1;

    for(int i = 0; models[i] != NULL; i++) {
        free(models[i]);
    }
    free(models);
    return 0;
}