#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include "network_server.h"
#include "list_skel.h"
#include "auxiliar.h"
#include <signal.h>

void sigint_handler(int signum) {
    network_server_request_shutdown();
    exit(0);
}

int main() {
    signal(SIGINT, sigint_handler);
    printf("Teste: network_server_init\n");
    int port = 12345;
    int sockfd = network_server_init(port);
    if (sockfd < 0) {
        printf("Falha ao iniciar o servidor!\n");
        return 1;
    } else {
        printf("Servidor iniciado na porta %d (sockfd=%d)\n", port, sockfd);
    }

    // Cria uma lista dummy para testar o loop principal
    struct list_t *list = list_skel_init();
    if (!list) {
        printf("Falha ao inicializar a lista!\n");
        network_server_close(sockfd);
        return 1;
    }

    // Testa o main loop (vai bloquear à espera de clientes, por isso só testa arranque)
    printf("Teste: network_main_loop (vai bloquear à espera de clientes, termine com Ctrl+C)\n");
    network_main_loop(sockfd, list);

    // Liberta a lista
    list_skel_destroy(list);

    // Testa o shutdown do servidor
    printf("Teste: network_server_request_shutdown\n");
    network_server_request_shutdown();

    printf("Testes de network_server concluídos.\n");
    return 0;
}