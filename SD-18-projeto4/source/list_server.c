/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <netdb.h>
#include <arpa/inet.h>

#include "network_server.h"
#include "list_skel.h"
#include "aux-private.h"
#include "zk_generic-private.h"
#include "zk_chain-private.h"
#include "network_client.h"
#include "client_stub.h"
#include "client_stub-private.h"
#include "list.h"

extern pthread_t all_threads[];
extern int total_threads_criadas;

struct rlist_t *prev_server = NULL;
struct rlist_t *next_server = NULL;
char next_addr_str[256] = {0};

// Atualiza next_addr_str quando a chain muda
static void on_chain_update(zhandle_t *zh, const struct chain_info *info) {
    if (!info || !info->next) {
        next_addr_str[0] = '\0';
        return;
    }
    char *addr = NULL;
    zk_get_node(zh, info->next, &addr);
    if (addr) {
        strncpy(next_addr_str, addr, sizeof(next_addr_str) - 1);
        next_addr_str[sizeof(next_addr_str) - 1] = '\0';
        free(addr);
    } else {
        next_addr_str[0] = '\0';
    }
}

void handle_sigint(int sig) {
    (void)sig;
    printf("\n");
    network_server_request_shutdown();
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Argumentos inválidos!\n");
        printf("Uso: ./binary/my_list_server: <IP:porto_zookeeper> <porto_servidor>\n");
        return -1;
    }
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, handle_sigint);

    const char *zk_addr = argv[1];
    short port = atoi(argv[2]);

    // Inicializa ligação ao ZooKeeper
    zk_user_t user;
    if (zk_init(&user, zk_addr, NULL) != 0) return -1;

    // Inicializa a estrutura chain_info
    struct chain_info info = {0};

    // Garante que /chain existe
    if (zk_chain_create_root(user.zh) != 0) {
        zk_close(&user);
        return -1;
    }

    // Obtem IP local
    char hostname[256];
    gethostname(hostname, sizeof(hostname));
    
    struct hostent *host_entry = gethostbyname(hostname);
    if (!host_entry || !host_entry->h_addr_list[0]) {
        fprintf(stderr, "Erro ao obter IP local\n");
        zk_chain_free(&info);
        zk_close(&user);
        return -1;
    }

    // Constroi string IP:porto
    char ip_str[INET_ADDRSTRLEN];
    strncpy(ip_str, inet_ntoa(*((struct in_addr*)host_entry->h_addr_list[0])), INET_ADDRSTRLEN);
    ip_str[INET_ADDRSTRLEN - 1] = '\0';

    char ip_port[256];
    snprintf(ip_port, sizeof(ip_port), "%s:%d", ip_str, port);

    // Verifica se já existe servidor com o mesmo IP:porto
    if (zk_chain_has_addr(user.zh, ip_port)) {
        fprintf(stderr, "Já existe um servidor com o mesmo IP:porto na cadeia.\n");
        zk_close(&user);
        return -1;
    }

    // Entra na cadeia (criar ZNode efémero/sequencial com IP:porto como conteúdo)
    if (zk_chain_join(user.zh, &info, ip_port) != 0) {
        zk_chain_free(&info);
        zk_close(&user);
        return -1;
    }

    // Inicializa servidor de rede
    int sockfd = network_server_init(port);
    if (sockfd < 0) {
        zk_chain_free(&info);
        zk_close(&user);
        return -1;
    }

    // Inicializa lista local
    struct list_t *list = list_skel_init();
    if (list == NULL) {
        network_server_close(sockfd);
        zk_chain_free(&info);
        zk_close(&user);
        return -1;
    }

    // Inicializa next_addr_str e regista callback
    on_chain_update(user.zh, &info);
    zk_chain_set_update(on_chain_update);

    // Instala watcher nos filhos de /chain
    if (zk_chain_install_watcher(user.zh, &info) != 0) {
        network_server_close(sockfd);
        list_skel_destroy(list);
        zk_chain_free(&info);
        zk_close(&user);
        return -1;
    }

    // Sincronização inicial com servidor antecessor
    if (info.prev) {
        char *prev_server_addr = NULL;
        if(info.prev) {
            zk_get_node(user.zh, info.prev, &prev_server_addr);
        }

        if(prev_server_addr) {
            prev_server = rlist_connect(prev_server_addr);
            if (prev_server) {
                // Envia OP_SYNC
                MessageT sync = MESSAGE_T__INIT;
                sync.opcode = MESSAGE_T__OPCODE__OP_SYNC;
                sync.c_type = MESSAGE_T__C_TYPE__CT_NONE;
                MessageT *sync_resp = network_send_receive(prev_server, &sync);
                if (!sync_resp ||
                    sync_resp->opcode != MESSAGE_T__OPCODE__OP_SYNC + 1 ||
                    sync_resp->c_type != MESSAGE_T__C_TYPE__CT_NONE ||
                    sync_resp->result != 0) {
                    fprintf(stderr, "Falha no handshake OP_SYNC com antecessor.\n");
                    if (sync_resp) message_t__free_unpacked(sync_resp, NULL);
                    rlist_disconnect(prev_server);
                    prev_server = NULL;
                } else {
                    message_t__free_unpacked(sync_resp, NULL);
                    FILE *old_stdout = stdout;
                    FILE *fp = fopen("carros_sync.txt", "w");
                    if (fp) stdout = fp;

                    rlist_order_by_year(prev_server);

                    if (fp) {
                        fclose(fp);
                        stdout = old_stdout;
                    }
                    rlist_disconnect(prev_server);
                    prev_server = NULL;
                }
            }
            free(prev_server_addr);
        }

        FILE *fp_read = fopen("carros_sync.txt", "r");
        if (fp_read) {
            char modelo[128], marca[128], combustivel[128];
            int ano;
            float preco;
            while(fscanf(fp_read, "Modelo: %127[^\n]\n Ano: %d\n Preço: %f\n Marca: %127[^\n]\n Combustível: %127[^\n]\n", 
                        modelo, &ano, &preco, marca, combustivel) == 5) {
                struct data_t *car = data_create(ano, preco, atoi(marca), modelo, atoi(combustivel));
                list_add(list, car);
                data_destroy(car);
            }
            fclose(fp_read);
            remove("carros_sync.txt");
        }
    }

    // Loop principal do servidor
    network_main_loop(sockfd, list);

    zk_close(&user);

    // Espera que todas as threads dos clientes terminem
    for (int i = 0; i < total_threads_criadas; i++) {
        pthread_join(all_threads[i], NULL);
    }
    write_server_event("CLOSE", port);

    pthread_mutex_destroy(&log_mutex);
    pthread_mutex_destroy(&list_mutex);
    pthread_mutex_destroy(&clients_mutex);

    list_skel_destroy(list);
    zk_chain_free(&info);

    return 0;
}