/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "network_server.h"
#include "list_skel.h"
#include "message-private.h"
#include "sdmessage.pb-c.h"

/* Estrutura para manter o estado do servidor */
struct server_info {
    int listening_socket;
    int shutdown_requested;
};
static struct server_info server_state = {-1, 0};

/* 
 * Prepara um socket de receção de pedidos de ligação num determinado porto.
 */
int network_server_init(short port) {
    int sockfd;
    struct sockaddr_in server;
    
    // Cria socket TCP
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Erro ao criar socket");
        return -1;
    }
    // Configura a socket para reutilizar endereço
    int opt = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Erro setsockopt");
        close(sockfd);
        return -1;
    }
    // Preenche estrutura server para bind 
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(port); 
    server.sin_addr.s_addr = htonl(INADDR_ANY); 
    
    // Faz o bind da socket
    if (bind(sockfd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Erro ao fazer bind");
        close(sockfd);
        return -1;
    }
    // Faz listen na socket para apenas 1 cliente de cada vez
    if (listen(sockfd, 1) < 0) {
        perror("Erro ao executar listen");
        close(sockfd);
        return -1;
    }
    // Guarda informação do servidor para uso posterior
    server_state.listening_socket = sockfd;
    server_state.shutdown_requested = 0;

    return sockfd;
}

/* 
 * Aceita conexões e processa pedidos dos clientes.
 */
int network_main_loop(int listening_socket, struct list_t *list) {
    if(listening_socket < 0 || list == NULL) return -1;
    int connsockfd; 
    struct sockaddr_in client;
    socklen_t size_client = sizeof(client);

    // Loop principal do servidor
    while (!server_state.shutdown_requested) {
        printf("Server ready, waiting for connections\n");

        // Aceita conexão de um cliente
        if ((connsockfd = accept(listening_socket, (struct sockaddr *)&client, &size_client)) < 0) {
            if (server_state.shutdown_requested) break;
            perror("Erro ao aceitar conexão");
            continue;
        }
        printf("Connection established!\n");

        // Processar pedidos deste cliente
        int client_active = 1;
        while (client_active && !server_state.shutdown_requested) {
            // Recebe a mensagem do cliente
            MessageT *request = network_receive(connsockfd);
            if (request == NULL) {
                printf("Cliente desconectado.\n");
                client_active = 0;
                break;
            }
            printf("Pedido: OPCODE=%d\n", request->opcode);

            // Entrega a mensagem ao skeleton para processamento
            if (invoke(request, list) != 0) {
                printf("Erro no processamento do pedido pelo skeleton\n");

                MessageT error_msg = MESSAGE_T__INIT;
                error_msg.opcode = MESSAGE_T__OPCODE__OP_ERROR;
                error_msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
                network_send(connsockfd, &error_msg);

                message_t__free_unpacked(request, NULL);
                client_active = 0;
                break;
            }
            printf("Resposta: OPCODE=%d\n", request->opcode);

            // Envia resposta ao cliente
            if (network_send(connsockfd, request) != 0) {
                printf("Erro ao enviar resposta ao cliente\n");
                message_t__free_unpacked(request, NULL);
                client_active = 0;
                break;
            }
            message_t__free_unpacked(request, NULL);
        }
        close(connsockfd);
        printf("Connection closed!\n");
    }
    return 0;
}

/* 
 * Desserializa a mensagem de pedido enviada pelo cliente.
 */
MessageT *network_receive(int client_socket) {
    if(client_socket < 0) return NULL;

    uint16_t net_msg_size;
    // Lê o tamanho da mensagem
    
    ssize_t n = read_all(client_socket, &net_msg_size, sizeof(net_msg_size));
    if (n == 0) {
        return NULL;
    } else if (n < 0) {
        perror("Erro ao ler tamanho da mensagem");
        return NULL;
    } else if (n != sizeof(net_msg_size)) {
        fprintf(stderr, "Leitura incompleta do tamanho da mensagem\n");
        return NULL;
    }
    size_t msg_size = ntohs(net_msg_size);

    // Aloca buffer para a mensagem
    uint8_t *buffer = malloc(msg_size);
    if (buffer == NULL) {
        perror("Erro ao alocar buffer");
        return NULL;
    }
    // Lê a mensagem serializada
    if (read_all(client_socket, buffer, msg_size) != (int)msg_size) {
        perror("Erro ao ler mensagem serializada");
        free(buffer);
        return NULL;
    }
    // Desserializa a mensagem
    MessageT *msg = message_t__unpack(NULL, msg_size, buffer);
    free(buffer);

    return msg;
}

/* 
 * Serializa e envia a mensagem de resposta ao cliente.
 */
int network_send(int client_socket, MessageT *msg) {
    if (client_socket < 0 || msg == NULL) return -1;

    // Serializa a mensagem
    size_t msg_size = message_t__get_packed_size(msg);
    uint8_t *buffer = malloc(msg_size);
    if (buffer == NULL) {
        perror("Erro ao alocar buffer");
        return -1;
    }
    message_t__pack(msg, buffer);

    // Envia o tamanho da mensagem
    uint16_t net_msg_size = htons((uint16_t)msg_size);
    if (write_all(client_socket, &net_msg_size, sizeof(net_msg_size)) != sizeof(net_msg_size)) {
        perror("Erro ao enviar tamanho");
        free(buffer);
        return -1;
    }
    // Envia a mensagem serializada
    if (write_all(client_socket, buffer, msg_size) != (int)msg_size) {
        perror("Erro ao enviar mensagem");
        free(buffer);
        return -1;
    }
    free(buffer);
    return 0;
}

/*
 * O servidor deixa de estar à escuta de conexões.
 */
int network_server_close(int socket) {
    int err = 0;
    if (socket >= 0) {
        if (close(socket) < 0) {
            perror("Erro ao fechar a socket");
            err = -1;
        }
    }
    server_state.listening_socket = -1;
    return err;
}

/*
 * Sinaliza término e fecha FDs internos
*/ 
void network_server_request_shutdown(void) {
    server_state.shutdown_requested = 1;
    if (server_state.listening_socket >= 0) {
        close(server_state.listening_socket);
        server_state.listening_socket = -1;
    }
    printf("Servidor em shutdown...\n");
    fflush(stdout);
}