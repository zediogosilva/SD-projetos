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
#include <pthread.h>
#include <sys/time.h>
#include <time.h>

#include "network_server.h"
#include "list_skel.h"
#include "message-private.h"
#include "sdmessage.pb-c.h"
#include "auxiliar.h"

/* Estrutura para manter o estado do servidor */
struct server_info {
    int listening_socket;
    int shutdown_requested;
};
static struct server_info server_state = {-1, 0};

/* Estrutura para passar argumentos à thread*/
struct thread_args {
    int connsockfd;
    struct sockaddr_in client_addr;
    struct list_t *list;
    int idx;
};

#define MAX_CLIENTES 5
static int num_clientes_ativos = 0;
static int server_port = 0;

/* Histórico de todas as threads criadas*/
#define MAX_TOTAL_THREADS 1000
static pthread_t all_threads[MAX_TOTAL_THREADS];
static int total_threads_criadas = 0; 

/* Função da thread para lidar com cada cliente */
void *client_thread_func(void *arg) {
    struct thread_args *args = (struct thread_args *)arg;
    int connsockfd = args->connsockfd;
    struct sockaddr_in client_addr = args->client_addr;
    struct list_t *list = args->list;
    
    // Regista CONNECT
    write_log(&client_addr, "CONNECT", NULL);

    while (1) {
        MessageT *request = network_receive(connsockfd);
        if (request == NULL) break;

        // Regista REQUEST
        write_log(&client_addr, "REQUEST", request);

        pthread_mutex_lock(&list_mutex);
        invoke(request, list);
        pthread_mutex_unlock(&list_mutex);

        network_send(connsockfd, request);
        message_t__free_unpacked(request, NULL);
    }
    close(connsockfd);

    // Regista CLOSE
    write_log(&client_addr, "CLOSE", NULL);

    pthread_mutex_lock(&clients_mutex);
    num_clientes_ativos--;
    pthread_mutex_unlock(&clients_mutex);

    printf("Client disconnected. Active clients: %d\n", num_clientes_ativos);

    free(args);
    pthread_exit(NULL);
}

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
    if (listen(sockfd, 5) < 0) {
        perror("Erro ao executar listen");
        close(sockfd);
        return -1;
    }
    // Guarda informação do servidor para uso posterior
    server_state.listening_socket = sockfd;
    server_state.shutdown_requested = 0;
    server_port = port;
    total_threads_criadas = 0;

    return sockfd;
}

/* 
 * Aceita conexões e processa pedidos dos clientes.
 */
int network_main_loop(int listening_socket, struct list_t *list) {
    if(listening_socket < 0 || list == NULL) return -1;

    write_server_event("START", server_port);

    int connsockfd; 
    struct sockaddr_in client;
    socklen_t size_client = sizeof(client);

    // Loop principal do servidor
    while (!server_state.shutdown_requested) {
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_ativos >= MAX_CLIENTES) {
            printf("Server is full, waiting for slots to free...\n");
        } else {
            printf("Server ready, waiting for connections\n");
        }
        pthread_mutex_unlock(&clients_mutex);

        // Aceita conexão de um cliente
        connsockfd = accept(listening_socket, (struct sockaddr *)&client, &size_client);
        if (connsockfd < 0) {
            if (server_state.shutdown_requested) break;
            perror("Erro ao aceitar conexão");
            continue;
        }

        // Main thread
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_ativos < MAX_CLIENTES) {
            num_clientes_ativos++;
            pthread_mutex_unlock(&clients_mutex);

            // Envia mensagem READY ao cliente
            MessageT ready_msg = MESSAGE_T__INIT;
            ready_msg.opcode = MESSAGE_T__OPCODE__OP_READY;
            ready_msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
            network_send(connsockfd, &ready_msg);

            struct thread_args *args = malloc(sizeof(struct thread_args));
            if (args == NULL) {
                perror("Erro ao alocar memória para thread_args");
                close(connsockfd);
                continue;
            }
            args->connsockfd = connsockfd;
            args->client_addr = client;
            args->list = list;

            pthread_t tid;
            if (pthread_create(&tid, NULL, client_thread_func, (void *)args) != 0) {
                perror("Erro ao criar thread de cliente");
                close(connsockfd);
                free(args);
                pthread_mutex_lock(&clients_mutex);
                num_clientes_ativos--;
                pthread_mutex_unlock(&clients_mutex);
                continue;
            }

            all_threads[total_threads_criadas++] = tid;
            
            printf("Client accept. Active clients: %d\n", num_clientes_ativos);
        } else {
            pthread_mutex_unlock(&clients_mutex);

            // Envia mensagem BUSY ao cliente
            MessageT busy_msg = MESSAGE_T__INIT;
            busy_msg.opcode = MESSAGE_T__OPCODE__OP_BUSY;
            busy_msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
            network_send(connsockfd, &busy_msg);
            close(connsockfd);
        }
    }

    for (int i = 0; i < total_threads_criadas; i++) {
        pthread_join(all_threads[i], NULL);
    }    
    write_server_event("CLOSE", server_port);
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
 * Sinaliza término do servidor.
*/ 
void network_server_request_shutdown(void) {
    server_state.shutdown_requested = 1;
    if (server_state.listening_socket >= 0) {
        write_server_event("SHUTDOWN", server_port);
        close(server_state.listening_socket);
        server_state.listening_socket = -1;
    }

    printf("Servidor em shutdown...\n");
    fflush(stdout);
}