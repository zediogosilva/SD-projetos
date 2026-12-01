#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "network_client.h"
#include "sdmessage.pb-c.h"
#include "client_stub.h"
#include "client_stub-private.h"
#include "message-private.h"

int main() {
    // Prepara dados para ligação ao servidor
    struct rlist_t rlist;
    rlist.server_address = "127.0.0.1";
    rlist.server_port = 12345;
    rlist.sockfd = -1;

    printf("Teste: network_connect\n");
    if (network_connect(&rlist) != 0) {
        printf("Falha ao conectar ao servidor!\n");
        return 1;
    } else {
        printf("Ligação ao servidor estabelecida.\n");
    }

    // Prepara uma mensagem de teste
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_GET;
    msg.c_type = MESSAGE_T__C_TYPE__CT_MARCA;
    // Preenche a estrutura Data
    Data data = DATA__INIT;
    data.marca = MARCA__MARCA_TOYOTA; // ou 0

    // Associa o Data à mensagem    
    msg.data = &data;

    printf("Teste: network_send_receive\n");
    MessageT *resp = network_send_receive(&rlist, &msg);
    if (resp == NULL) {
        printf("Falha ao receber resposta do servidor!\n");
    } else {
        printf("Resposta recebida: OPCODE=%d\n", resp->opcode);
        message_t__free_unpacked(resp, NULL);
    }

    printf("Teste: network_close\n");
    network_close(&rlist);

    printf("Testes de network_client concluídos.\n");
    return 0;
}