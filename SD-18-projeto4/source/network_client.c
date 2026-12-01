/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include "network_client.h"
#include "client_stub.h"
#include "client_stub-private.h"
#include "sdmessage.pb-c.h"
#include "message-private.h"

/*
 * Espera para receber a mensagem inicial (READY ou BUSY) do servidor após a conexão.
 */
int network_wait_initial(int sockfd) {
    if (sockfd < 0) return -1;

    // Recebe o tamanho da mensagem
    uint16_t net_msg_size;
    if (read_all(sockfd, &net_msg_size, sizeof(net_msg_size)) != sizeof(net_msg_size)) {
        perror("Erro a ler tamanho da mensagem inicial");
        return -1;
    }
    size_t msg_size = ntohs(net_msg_size);

    // Recebe a mensagem serializada
    uint8_t *buffer = malloc(msg_size);
    if (buffer == NULL) return -1;
    if (read_all(sockfd, buffer, msg_size) != (int)msg_size) {
        perror("Erro a ler mensagem inicial");
        free(buffer);
        return -1;
    }
    // Desserializa a mensagem
    MessageT *init_msg = message_t__unpack(NULL, msg_size, buffer);
    free(buffer);

    if (init_msg == NULL) {
        printf("Erro ao receber mensagem inicial do servidor.\n");
        return -1;
    }
    if (init_msg->opcode == MESSAGE_T__OPCODE__OP_BUSY) {
        printf("Server busy. Try again later.\n");
        message_t__free_unpacked(init_msg, NULL);
        return -1;
    }
    if (init_msg->opcode == MESSAGE_T__OPCODE__OP_READY) {
        printf("Conectado ao servidor.\n");
        message_t__free_unpacked(init_msg, NULL);
        return 0;
    }

    message_t__free_unpacked(init_msg, NULL);
    return -1;
}

/*
 * Cria a ligação com o servidor e liga-se a este.
 */
int network_connect(struct rlist_t *rlist) {
    if (rlist == NULL || rlist->server_address == NULL || rlist->server_port <= 0) {
        return -1;
    }

    rlist->sockfd = -1;
    int sockfd;
    struct sockaddr_in server_addr;

    // Cria a socket TCP
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Erro ao criar socket TCP");
        return -1;
    }

    // Limpa e configura a estrutura do endereço do servidor
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(rlist->server_port);

    // Converte o endereço IP do servidor em formato binário
    if (inet_pton(AF_INET, rlist->server_address, &server_addr.sin_addr) <= 0) {
        printf("Erro ao converter IP\n");
        close(sockfd);
        return -1;
    }

    // Liga-se ao servidor
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        return -1;
    }

    if (network_wait_initial(sockfd) != 0) {
        network_close(rlist);
        return -1;
    }

    rlist->sockfd = sockfd;
    return 0;
}

/* 
 * Envia uma mensagem serializada ao servidor e espera pela resposta.
 */
MessageT *network_send_receive(struct rlist_t *rlist, MessageT *msg) {
    if (rlist == NULL || msg == NULL || rlist->sockfd < 0) return NULL;

    pthread_mutex_lock(&rlist->mutex);

    int sockfd = rlist->sockfd;
    if (sockfd < 0)
        return NULL;

    // Serializa a mensagem
    size_t msg_size = message_t__get_packed_size(msg);
    uint8_t *buffer = malloc(msg_size);
    if (buffer == NULL)
        return NULL;
    message_t__pack(msg, buffer);

    // Envia o tamanho da mensagem 
    uint16_t net_msg_size = htons((uint16_t)msg_size);
    if (write_all(sockfd, &net_msg_size, sizeof(net_msg_size)) != sizeof(net_msg_size)) {
        perror("Erro a enviar tamanho");
        free(buffer);
        return NULL;
    }

    // Envia a mensagem serializada
    if (write_all(sockfd, buffer, msg_size) != (int)msg_size) {
        perror("Erro a enviar mensagem");
        free(buffer);
        return NULL;
    }
    free(buffer);

    // Recebe o tamanho da resposta
    uint16_t net_resp_size;
    if (read_all(sockfd, &net_resp_size, sizeof(net_resp_size)) != sizeof(net_resp_size)) {
        perror("Erro a ler tamanho da resposta");
        return NULL;
    }  
    size_t resp_size = ntohs(net_resp_size);

    // Recebe a resposta serializada
    uint8_t *resp_buf = malloc(resp_size);
    if (resp_buf == NULL)
        return NULL;
    if (read_all(sockfd, resp_buf, resp_size) != (int)resp_size) {
        perror("Erro a ler resposta");
        free(resp_buf);
        return NULL;
    }

    // Desserializa a resposta
    MessageT *resp_msg = message_t__unpack(NULL, resp_size, resp_buf);
    free(resp_buf);

    pthread_mutex_unlock(&rlist->mutex);
    return resp_msg;
}

/* 
 * Fecha a ligação estabelecida com o servidor.
 */
int network_close(struct rlist_t *rlist) {
    if (rlist == NULL || rlist->sockfd < 0) {
        return -1;
    }
    if (close(rlist->sockfd) < 0) {
        perror("Erro ao fechar socket");
        return -1;
    }
    rlist->sockfd = -1;
    return 0;
}