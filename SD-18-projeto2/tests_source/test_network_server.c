#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "network_server.h"
#include "sdmessage.pb-c.h"

int main() {
    // Testa network_server_init e network_server_close
    printf("Teste: network_server_init e network_server_close\n");
    int sockfd = network_server_init(12345); // Porto de teste
    if (sockfd < 0) {
        printf("Erro ao inicializar servidor!\n");
    } else {
        printf("Servidor inicializado com sockfd=%d\n", sockfd);
        int close_res = network_server_close(sockfd);
        printf("network_server_close: %s\n", close_res == 0 ? "sucesso" : "erro");
    }

    // Testa network_server_request_shutdown (não afeta nada se não houver socket aberto)
    printf("Teste: network_server_request_shutdown\n");
    network_server_request_shutdown();

    // Testa network_send e network_receive (simulação com socket inválido)
    printf("Teste: network_send e network_receive com socket inválido\n");
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_SIZE;
    msg.c_type = MESSAGE_T__C_TYPE__CT_NONE;
    int send_res = network_send(-1, &msg);
    printf("network_send com socket inválido: %s\n", send_res == -1 ? "correto" : "erro");

    MessageT *recv_msg = network_receive(-1);
    printf("network_receive com socket inválido: %s\n", recv_msg == NULL ? "correto" : "erro");

    return 0;
}