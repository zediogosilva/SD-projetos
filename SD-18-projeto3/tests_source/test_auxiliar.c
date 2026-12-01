#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "auxiliar.h"
#include "sdmessage.pb-c.h"

int main() {
    // Teste das funções de conversão de enums
    printf("OPCODE 1: %s\n", opcode_to_str(1));
    printf("CTYPE 2: %s\n", ctype_to_str(2));
    printf("MARCA 0: %s\n", marca_to_str(0));
    printf("COMBUSTIVEL 1: %s\n", combustivel_to_str(1));

    // Teste da função get_arguments
    MessageT msg = MESSAGE_T__INIT;
    msg.opcode = MESSAGE_T__OPCODE__OP_ADD;
    msg.c_type = MESSAGE_T__C_TYPE__CT_DATA;
    Data data = DATA__INIT;
    data.modelo = "Corolla";
    data.ano = 2021;
    data.preco = 20000.0;
    data.marca = 0; // TOYOTA
    data.combustivel = 1; // GASOLEO
    msg.data = &data;

    printf("get_arguments (OP_ADD): %s\n", get_arguments(&msg));

    // Teste da função write_log
    struct sockaddr_in client_addr;
    memset(&client_addr, 0, sizeof(client_addr));
    client_addr.sin_family = AF_INET;
    client_addr.sin_port = htons(12345);
    inet_pton(AF_INET, "127.0.0.1", &client_addr.sin_addr);

    write_log(&client_addr, "CONNECT", NULL);
    write_log(&client_addr, "REQUEST", &msg);
    write_log(&client_addr, "CLOSE", NULL);

    // Teste da função write_server_event
    int fake_socket = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(1024);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    bind(fake_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));

    write_server_event("SERVER START", fake_socket);
    write_server_event("SERVER SHUTDOWN", fake_socket);

    close(fake_socket);

    printf("Testes de auxiliar concluídos. Verifique o ficheiro server.log.\n");
    return 0;
}