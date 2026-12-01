/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 *
 * Este ficheiro define funções do Zookeeper para descobrir o head e o tail da cadeia, instalar watchers
 * para monitorizar alterações nos servidores ativos e atualizar o destino dos pedidos do cliente.
 */

#ifndef ZK_CLIENTVIEW_PRIVATE_H
#define ZK_CLIENTVIEW_PRIVATE_H

#include <zookeeper/zookeeper.h>
#include "zk_generic-private.h"

// Estrutura com o estado da visão do cliente
struct zk_clientview {
    zk_user_t user;
    char head_server[256];
    char tail_server[256];
    void (*update)(void *ctx, const char *new_head, const char *new_tail);
    void *update_ctx;
};


/**
 * Inicializa a estrutura de visão do cliente e estabelece ligação ao ZooKeeper.
 * Retorna ponteiro para a estrutura inicializada ou NULL em caso de erro.  
 */
struct zk_clientview *zk_clientview_init(const char *zk_addr);

/**
 * Liberta toda a memória alocada pela estrutura de visão do cliente.
 */
void zk_clientview_destroy(struct zk_clientview *cv);

/**
 * Obtém o endereço do servidor head atual da cadeia.
 * Retorna 0 em caso de sucesso, -1 em caso de erro. 
 */
int zk_clientview_get_head(struct zk_clientview *cv, char **out);

/**
 * Obtém o endereço do servidor tail atual da cadeia.
 * Retorna 0 em caso de sucesso, -1 em caso de erro. 
 */ 
int zk_clientview_get_tail(struct zk_clientview *cv, char **out);

/**
 * Instala um watcher para monitorizar alterações nos servidores ativos da cadeia.
 * Atualiza automaticamente o head e tail na estrutura do cliente.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_clientview_watch_chain(struct zk_clientview *cv);

/**
 * 
 */
void zk_clientview_set_update(struct zk_clientview *cv, void (*cb)(void*, const char*, const char*), void *ctx);

#endif