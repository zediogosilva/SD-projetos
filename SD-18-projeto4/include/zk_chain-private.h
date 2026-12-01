/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 * 
 * Este ficheiro define funções do Zookeeper para inicializar a cadeia, 
 * adicionar servidores, atualizar a estrutura da cadeia, 
 * instalar watchers para monitorizar mudanças e libertar recursos associados.
 */

#ifndef ZK_CHAIN_PRIVATE_H
#define ZK_CHAIN_PRIVATE_H

#include <zookeeper/zookeeper.h>
#include <pthread.h>

// Estrutura que representa um servidor na cadeia
struct chain_info {
    char *my_path;
    char *prev;
    char *next;
    char **children;
    int num_children;
    pthread_mutex_t lock;
};

typedef void (*chain_update_callback)(zhandle_t *zh, const struct chain_info *info);

void zk_chain_set_update(chain_update_callback cb);

/**
 * Garante que o ZNode /chain existe no Zookeeper.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_chain_create_root(zhandle_t *zh);

/**
 * Adiciona o servidor atual à cadeia de replicação.
 * Cria um ZNode filho de /chain, efémero e sequencial.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_chain_join(zhandle_t *zh, struct chain_info *info, const char *server_info);

/**
 * Verifica se já existe um servidor com o IP:porto especificado na cadeia.
 * Retorna 1 se existir, 0 caso contrário.
 */
int zk_chain_has_addr(zhandle_t *zh, const char *ip_port);

/**
 * Recolhe e ordena os filhos de /chain, identifica o antecessor e sucessor.
 * Atualiza também a lista de filhos e o número de servidores ativos.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_chain_refresh(zhandle_t *zh, struct chain_info *info);

/**
 * Permite ser notificado automaticamente quando há alterações na cadeia.
 * Retorna 0 em caso de sucesso, -1 em caso de erro.
 */
int zk_chain_install_watcher(zhandle_t *zh, struct chain_info *info);

/**
 * Liberta toda a memória alocada pela estrutura chain_info.
 */
void zk_chain_free(struct chain_info *info);

/**
 * Liberta a memória alocada para o array de filhos da estrutura chain_info.
 */
void free_chain_children(struct chain_info *info);

/**
 * Atualiza os campos prev e next da estrutura chain_info com base na posição do servidor na cadeia.
 */
void update_prev_next(struct chain_info *info);

#endif