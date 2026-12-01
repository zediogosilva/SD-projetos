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
#include <errno.h>

#include "network_server.h"
#include "list_skel.h"
#include "message-private.h"
#include "sdmessage.pb-c.h"
#include "aux-private.h"
#include "network_client.h"
#include "client_stub.h"
#include "client_stub-private.h"

extern struct rlist_t *next_server;
extern char next_addr_str[256];

static pthread_mutex_t next_conn_mutex = PTHREAD_MUTEX_INITIALIZER;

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
static int num_clientes_reservados = 0;
extern pthread_mutex_t clients_mutex;
int server_port = 0;

/* Histórico de todas as threads criadas*/
#define MAX_TOTAL_THREADS 1000
pthread_t all_threads[MAX_TOTAL_THREADS];
int total_threads_criadas = 0; 

static MessageT *clone_add_del_request(const MessageT *src) {
    if (!src) return NULL;
    MessageT *m = malloc(sizeof(MessageT));
    message_t__init(m);
    m->opcode = src->opcode;
    m->c_type = src->c_type;

    // ADD: CT_DATA
    if (src->opcode == MESSAGE_T__OPCODE__OP_ADD &&
        src->c_type == MESSAGE_T__C_TYPE__CT_DATA && src->data) {
        m->data = malloc(sizeof(Data));
        data__init(m->data);
        m->data->modelo = src->data->modelo ? strdup(src->data->modelo) : NULL;
        m->data->ano = src->data->ano;
        m->data->preco = src->data->preco;
        m->data->marca = src->data->marca;
        m->data->combustivel = src->data->combustivel;
    }
    // DEL: CT_MODEL 
    else if (src->opcode == MESSAGE_T__OPCODE__OP_DEL &&
               src->c_type == MESSAGE_T__C_TYPE__CT_MODEL) {
        const char *modelo = NULL;
        if (src->data && src->data->modelo) modelo = src->data->modelo;
        else if (src->n_models > 0 && src->models && src->models[0]) modelo = src->models[0];
        if (modelo) {
            m->n_models = 1;
            m->models = malloc(sizeof(char*));
            m->models[0] = strdup(modelo);
        }
    }
    return m;
}

static void free_add_del_request(MessageT *m) {
    if (!m) return;
    if (m->data) {
        if (m->data->modelo) free(m->data->modelo);
        free(m->data);
    }
    if (m->models) {
        for (size_t i = 0; i < m->n_models; i++) {
            if (m->models[i]) free(m->models[i]);
        }
        free(m->models);
    }
    free(m);
}

// Garante ligação ao sucessor usando next_addr_str
static int next_connected() {
    pthread_mutex_lock(&next_conn_mutex);

    // Sem sucessor conhecido
    if (next_addr_str[0] == '\0') {
        if (next_server) { 
            rlist_disconnect(next_server); 
            next_server = NULL; 
        }
        pthread_mutex_unlock(&next_conn_mutex);
        return -1;
    }

    // Se já ligado a outro endereço, fecha para forçar reconexão
    if (next_server) {
        char current[256];
        snprintf(current, sizeof(current), "%s:%d", next_server->server_address, next_server->server_port);
        if (strcmp(current, next_addr_str) != 0) {
            rlist_disconnect(next_server);
            next_server = NULL;
        }
    }

    // Conecta ao sucessor
    if (!next_server) {
        next_server = rlist_connect(next_addr_str);
        if (!next_server || next_server->sockfd < 0) {
            next_server = NULL;
            pthread_mutex_unlock(&next_conn_mutex);
            return -1;
        }
    }

    pthread_mutex_unlock(&next_conn_mutex);
    return 0;
}

/* Propagar as modificações para o servidor sucessor. */
static int request_to_next(MessageT *request) {
    if (request->opcode != MESSAGE_T__OPCODE__OP_ADD &&
        request->opcode != MESSAGE_T__OPCODE__OP_DEL) return 0;
    if (next_addr_str[0] == '\0') return 0;

    // Conectar ao sucessor 
    if (next_connected() != 0) return -1;

    MessageT prop = MESSAGE_T__INIT;
    prop.opcode = MESSAGE_T__OPCODE__OP_PROP;
    prop.c_type = MESSAGE_T__C_TYPE__CT_NONE;

    // Handshake para o sucessor saber que é para propagar
    MessageT *handshake = network_send_receive(next_server, &prop);
    if (!handshake) {
        pthread_mutex_lock(&next_conn_mutex);
        if (next_server) { 
            rlist_disconnect(next_server); 
            next_server = NULL; 
        }
        pthread_mutex_unlock(&next_conn_mutex);
        if (next_connected() != 0) return -1;
        handshake = network_send_receive(next_server, &prop);
        if (!handshake) return -1;
    }
    int ok_hs = (handshake->opcode == MESSAGE_T__OPCODE__OP_PROP + 1 && handshake->result == 1);
    message_t__free_unpacked(handshake, NULL);
    if (!ok_hs) return -1;

    // Enviar a modificação a propagar 
    MessageT *resp = network_send_receive(next_server, request);
    if (!resp) {
        pthread_mutex_lock(&next_conn_mutex);
        if (next_server) { 
            rlist_disconnect(next_server); 
            next_server = NULL; 
        }
        pthread_mutex_unlock(&next_conn_mutex);

        if (next_connected() != 0) return -1;
        resp = network_send_receive(next_server, request);
        if (!resp) return -1;
    }
    // Validar que o sucessor aplicou a mesma operação
    int ok = 1;
    if (resp->opcode != request->opcode + 1 || resp->c_type != MESSAGE_T__C_TYPE__CT_NONE) ok = 0;
    message_t__free_unpacked(resp, NULL);
    return ok ? 0 : -1;
}

/* Processa o pedido do cliente e propaga-o para o servidor sucessor */
static void process_request(int connsockfd, struct sockaddr_in *client_addr, struct list_t *list, MessageT *request) {
    write_log(client_addr, "REQUEST", request);

    MessageT *forward = NULL;
    if (request->opcode == MESSAGE_T__OPCODE__OP_ADD ||
        request->opcode == MESSAGE_T__OPCODE__OP_DEL) {
        forward = clone_add_del_request(request);
    }

    pthread_mutex_lock(&list_mutex);
    invoke(request, list);

    int valid = 0;
    if (forward) {
        valid = request_to_next(forward);
        free_add_del_request(forward);
    }
    pthread_mutex_unlock(&list_mutex);

    if (valid != 0) {
        request->result = -1;
        fprintf(stderr, "[Process] Falha na propagação para sucessor.\n");
    }

    network_send(connsockfd, request);
}


/* Função da thread para lidar com cada cliente */
void *client_thread_func(void *arg) {
    struct thread_args *args = (struct thread_args *)arg;
    int connsockfd = args->connsockfd;
    struct sockaddr_in client_addr = args->client_addr;
    struct list_t *list = args->list;

    // Lê a primeira mensagem se OP_SYNC, OP_PROP ou cliente
    MessageT *msg = network_receive(connsockfd);

    if (!msg) {
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_reservados > 0) num_clientes_reservados--;
        pthread_mutex_unlock(&clients_mutex);
        close(connsockfd);
        free(args);
        pthread_exit(NULL);
    }

    // Faz a sincronização com o sucessor
    if (msg && msg->opcode == MESSAGE_T__OPCODE__OP_SYNC) {
        msg->opcode = MESSAGE_T__OPCODE__OP_SYNC + 1;
        msg->c_type = MESSAGE_T__C_TYPE__CT_NONE;
        msg->result = 0;
        (void)network_send(connsockfd, msg);
        message_t__free_unpacked(msg, NULL);

        // Processa apenas um pedido (rlist_order_by_year) de sync e fecha
        MessageT *request = network_receive(connsockfd);
        if (request) {
            pthread_mutex_lock(&list_mutex);
            invoke(request, list);
            pthread_mutex_unlock(&list_mutex);
            (void)network_send(connsockfd, request);
            message_t__free_unpacked(request, NULL);
        }
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_reservados > 0) num_clientes_reservados--;
        pthread_mutex_unlock(&clients_mutex);
        close(connsockfd);
        free(args);
        pthread_exit(NULL);
    }

    // Verifica se é uma propagação
    if (msg && msg->opcode == MESSAGE_T__OPCODE__OP_PROP) {
        msg->opcode = MESSAGE_T__OPCODE__OP_PROP + 1;
        msg->c_type = MESSAGE_T__C_TYPE__CT_NONE;
        msg->result = 1;
        (void)network_send(connsockfd, msg);
        message_t__free_unpacked(msg, NULL);

        MessageT *request = network_receive(connsockfd);
        if (request) {
            MessageT *forward = clone_add_del_request(request);

            pthread_mutex_lock(&list_mutex);
            invoke(request, list);
            pthread_mutex_unlock(&list_mutex);

            int valid = 0;
            if (forward) {
                valid = request_to_next(forward);
                free_add_del_request(forward);
            }

            if (valid != 0) {
                request->result = -1;
                fprintf(stderr, "[PROP] Falha na propagação para sucessor.\n");
            }

            (void)network_send(connsockfd, request);
            message_t__free_unpacked(request, NULL);
        } else {
            fprintf(stderr, "[PROP] não recebeu request após handshake\n");
        }
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_reservados > 0) num_clientes_reservados--;
        pthread_mutex_unlock(&clients_mutex);
        close(connsockfd);
        free(args);
        pthread_exit(NULL);
    }

    // Processa o cliente
    pthread_mutex_lock(&clients_mutex);
    if (num_clientes_reservados > 0) num_clientes_reservados--;
    num_clientes_ativos++;
    pthread_mutex_unlock(&clients_mutex);
    printf("Client accept. Active clients: %d\n", num_clientes_ativos);
    write_log(&client_addr, "CONNECT", NULL);

    if (msg) {
        process_request(connsockfd, &client_addr, list, msg);
        message_t__free_unpacked(msg, NULL);
    }

    while (1) {
        MessageT *request = network_receive(connsockfd);
        if (request == NULL) break;

        process_request(connsockfd, &client_addr, list, request);
        message_t__free_unpacked(request, NULL);
    }
    close(connsockfd);
    write_log(&client_addr, "CLOSE", NULL);

    pthread_mutex_lock(&clients_mutex);
    num_clientes_ativos--;
    pthread_mutex_unlock(&clients_mutex);

    printf("Client disconnected. Active clients: %d\n", num_clientes_ativos);
    free(args);
    pthread_exit(NULL);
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

        int can_accept = 0;
        pthread_mutex_lock(&clients_mutex);
        if (num_clientes_ativos + num_clientes_reservados < MAX_CLIENTES) {
            num_clientes_reservados++; 
            can_accept = 1;
        }
        pthread_mutex_unlock(&clients_mutex);

        if (can_accept) {
            MessageT ready_msg = MESSAGE_T__INIT;
            ready_msg.opcode = MESSAGE_T__OPCODE__OP_READY;
            ready_msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
            network_send(connsockfd, &ready_msg);

            struct thread_args *args = malloc(sizeof(struct thread_args));
            if (!args) { perror("Erro ao alocar thread_args"); close(connsockfd);
                pthread_mutex_lock(&clients_mutex);
                num_clientes_reservados--; 
                pthread_mutex_unlock(&clients_mutex);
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
                num_clientes_reservados--;
                pthread_mutex_unlock(&clients_mutex);
                continue;
            }
            all_threads[total_threads_criadas++] = tid;
        } else {
            MessageT busy_msg = MESSAGE_T__INIT;
            busy_msg.opcode = MESSAGE_T__OPCODE__OP_BUSY;
            busy_msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
            network_send(connsockfd, &busy_msg);
            close(connsockfd);
        }
    }   
    return 0;
}

/* 
 * Prepara um socket de receção de pedidos de ligação num determinado porto.
 */
int network_server_init(short port) {
    int sockfd;
    struct sockaddr_in server;

    server_port = port;
    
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
    if (listen(sockfd, 30) < 0) {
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
 * Desserializa a mensagem de pedido enviada pelo cliente.
 */
MessageT *network_receive(int client_socket) {
    if(client_socket < 0) return NULL;

    // Lê o tamanho da mensagem
    uint16_t net_msg_size;
    ssize_t n = read_all(client_socket, &net_msg_size, sizeof(net_msg_size));
    if (n == 0) {
        return NULL;
    } else if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) return NULL;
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
    n = read_all(client_socket, buffer, msg_size);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) { 
            free(buffer); 
            return NULL; 
        }
        perror("Erro ao ler mensagem serializada");
        free(buffer);
        return NULL;
    }
    else if (n != (int)msg_size) {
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