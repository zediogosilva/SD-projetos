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

#include "network_server.h"
#include "list_skel.h"
#include "auxiliar.h"

void handle_sigint(int sig) {
    (void)sig;
    printf("\n");
    network_server_request_shutdown();
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Argumentos inválidos!\n");
        printf("Uso: ./binary/my_list_server: <porto>\n");
        return -1;
    }
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, handle_sigint);

    short port = atoi(argv[1]);
    int sockfd = network_server_init(port);
    if (sockfd < 0) {
        fprintf(stderr, "Erro ao inicializar servidor\n");
        return -1;
    }

    struct list_t *list = list_skel_init();
    if (list == NULL) {
        fprintf(stderr, "Erro ao inicializar skeleton\n");
        network_server_close(sockfd);
        return -1;
    }
    // Loop principal
    network_main_loop(sockfd, list);

    pthread_mutex_destroy(&log_mutex);
    pthread_mutex_destroy(&list_mutex);
    pthread_mutex_destroy(&clients_mutex);

    list_skel_destroy(list);


    return 0;
}