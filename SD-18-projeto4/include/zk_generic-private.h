/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 * 
 * Este ficheiro define as funções genéricas do ZooKeeper para
 * inicializar a ligação, criar e gerir ZNodes, ler e alterar dados,
 * e fechar a ligação.
 */

#ifndef ZK_GENERIC_PRIVATE_H
#define ZK_GENERIC_PRIVATE_H

#include <zookeeper/zookeeper.h>

// Estrutura que representa um utilizador do ZooKeeper
typedef struct {
    zhandle_t *zh;
    int connected;
} zk_user_t;

/**
 * Inicializa a estrutura do cliente e liga ao ZooKeeper.
 * Retorna 0 (OK), -1 em caso de erro.
 */
int zk_init(zk_user_t *user, const char *hostport, watcher_fn watcher);

/**
 * Fecha a ligação ao ZooKeeper.
 */
void zk_close(zk_user_t *user);

/**
 * Cria um ZNode no ZooKeeper.
 * Retorna 0 (OK), -1 em caso de erro.
 */
int zk_create_node(zhandle_t *zh, const char *path, const char *value, int flags, char *real_path, int real_path_len);

/**
 * Lê o valor de um nó.
 * Retorna 0 (OK), -1 em caso de erro.
 */
int zk_get_node(zhandle_t *zh, const char *path, char **data_out);

/**
 * Altera o valor de um ZNode.
 * Retorna 0 (OK), -1 em caso de erro.
 */
int zk_set_node(zhandle_t *zh, const char *path, const char *value);

/**
 * Obtém a lista de filhos de um ZNode no ZooKeeper.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_get_children(zhandle_t *zh, const char *path, struct String_vector *children_out);

/**
 * Instala um watcher sobre alterações dos filhos de um ZNode.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_watch_children(zhandle_t *zh, const char *path, watcher_fn watcher, void *context);

#endif