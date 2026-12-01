/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 * 
 * Este ficheiro define as funções auxiliares para guardar
 * informação entre os clientes e o servidor.
 */

#ifndef AUXILIAR_H
#define AUXILIAR_H

#include <netinet/in.h>
#include "sdmessage.pb-c.h"

extern pthread_mutex_t clients_mutex;
extern pthread_mutex_t list_mutex;
extern pthread_mutex_t log_mutex;

/**
 * Converte o opcode para uma string legível.
 */
const char *opcode_to_str(int opcode);

/**
 * Converte o ctype para uma string legível.
 */
const char *ctype_to_str(int ctype);

/**
 * Converte o valor da marca para uma string legível.
 */
const char *marca_to_str(int m);

/**
 * Converte o valor do combustível para uma string legível.
 */
const char *combustivel_to_str(int c);

/**
 * Extrai os argumentos relevantes de um pedido para o log.
 */
const char *get_arguments(MessageT *msg);

/**
 * Escreve um evento de cliente (CONNECT, REQUEST, CLOSE) no ficheiro server.log,
 * incluindo timestamp, endereço do cliente, tipo de evento e detalhes do pedido.
 */
void write_log(struct sockaddr_in *client_addr, const char *event_type, MessageT *msg);

/**
 * Escreve um evento de servidor (START, SHUTDOWN) no ficheiro server.log,
 * incluindo timestamp, porta do servidor e tipo de evento.
 */
void write_server_event(const char *event, int listening_socket);

#endif