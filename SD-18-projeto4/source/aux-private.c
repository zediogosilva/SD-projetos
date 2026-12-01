/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/time.h>
#include <arpa/inet.h>

#include "aux-private.h"
#include "sdmessage.pb-c.h"
#include "data.h"

pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t list_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

extern int server_port;

const char *enum_to_str(const ProtobufCEnumDescriptor *desc, int value) {
    for (unsigned i = 0; i < desc->n_values; i++) {
        if (desc->values[i].value == value)
            return desc->values[i].name;
    }
    return "UNDEFINED";
}
const char *opcode_to_str(int opcode) {
    return enum_to_str(&message_t__opcode__descriptor, opcode);
}
const char *ctype_to_str(int ctype) {
    return enum_to_str(&message_t__c_type__descriptor, ctype);
}
const char *marca_to_str(int m) {
    return enum_to_str(&marca__descriptor, m);
}
const char *combustivel_to_str(int c) {
    return enum_to_str(&combustivel__descriptor, c);
}

const char *get_arguments(MessageT *msg) {
    if (msg == NULL) return NULL;

    static char buf[128];
    switch (msg->opcode) {
        case MESSAGE_T__OPCODE__OP_ADD:
            if (msg->data) {
                snprintf(buf, sizeof(buf),
                         "%s %d %.2f %d-%s %d-%s",
                         msg->data->modelo ? msg->data->modelo : "NULL",
                         msg->data->ano,
                         msg->data->preco,
                         msg->data->marca,
                         marca_to_str(msg->data->marca),
                         msg->data->combustivel,
                         combustivel_to_str(msg->data->combustivel));
                return buf;
            } 
            else return NULL;

        case MESSAGE_T__OPCODE__OP_GET:
            snprintf(buf, sizeof(buf), "%d-%s", msg->result, marca_to_str(msg->result));
            return buf;

        case MESSAGE_T__OPCODE__OP_GETLISTBYTEAR:
            snprintf(buf, sizeof(buf), "%d", msg->result);
            return buf;

        case MESSAGE_T__OPCODE__OP_DEL:
            if (msg->n_models > 0 && msg->models && msg->models[0]) {
                return msg->models[0];
            } 
            else return NULL;

        default:
            return NULL;
    }
}

/* Função que escreve as estatisticas do servidor no log*/
void write_log(struct sockaddr_in *client_addr, const char *event_type, MessageT *msg) {
    pthread_mutex_lock(&log_mutex);

    char logname[64];
    snprintf(logname, sizeof(logname), "server_%d.log", server_port);

    // Abre o ficheiro de log
    FILE *log = fopen(logname, "a");
    if (!log) {
        perror("Erro ao abrir server.log");
        pthread_mutex_unlock(&log_mutex);
        return;
    }
    // Obtem o tempo atual
    struct timeval tv;
    gettimeofday(&tv, NULL);
    long long timestamp = (long long)tv.tv_sec; 

    // Extrai os detalhes do cliente
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_addr->sin_addr), client_ip, INET_ADDRSTRLEN);
    int port = ntohs(client_addr->sin_port);

    // Escreve no log
    if (strcmp(event_type, "REQUEST") == 0 && msg != NULL) {
        const char *op_str = opcode_to_str(msg->opcode);
        const char *ct_str = ctype_to_str(msg->c_type);
        const char *arg = get_arguments(msg);
        
        if (arg) {
            fprintf(log, "%lld %s:%d %s %s %s %s\n",
                timestamp, client_ip, port, event_type, op_str, ct_str, arg);
        }
        else {
            fprintf(log, "%lld %s:%d %s %s %s\n",
                timestamp, client_ip, port, event_type, op_str, ct_str);
        }
    } else {
        fprintf(log, "%lld %s:%d %s\n",
                timestamp, client_ip, port, event_type);
    }

    fclose(log);
    pthread_mutex_unlock(&log_mutex);
}

/* Função sobre o arranque e fecho do servidor */
void write_server_event(const char *event, int port) {
    pthread_mutex_lock(&log_mutex);

    char logname[64];
    snprintf(logname, sizeof(logname), "server_%d.log", port);

    FILE *log = fopen(logname, "a");
    if (!log) {
        pthread_mutex_unlock(&log_mutex);
        return;
    }
    struct timeval tv;
    gettimeofday(&tv, NULL);
    long long timestamp = (long long)tv.tv_sec;

    fprintf(log, "%lld SERVER:%d %s\n", timestamp, port, event);
    fclose(log);
    pthread_mutex_unlock(&log_mutex);
}

/* Extrai os dados de um carro de uma mensagem */
struct data_t *data_from_message(MessageT *msg) {
    if (!msg || !msg->data) return NULL;
    return data_create(
        msg->data->ano,
        msg->data->preco,
        msg->data->marca,
        msg->data->modelo,
        msg->data->combustivel
    );
}