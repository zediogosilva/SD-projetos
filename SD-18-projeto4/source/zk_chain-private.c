/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zk_chain-private.h"
#include "zk_generic-private.h"

#define CHAIN_ROOT "/chain"

static chain_update_callback chain_update_cb = NULL;

/* CallBack para endereço do sucessor */
void zk_chain_set_update(chain_update_callback cb) {
    chain_update_cb = cb;
}


/* Compara duas strings */
static int cmp_str(const void *a, const void *b) {
    const char *str_a = *(const char **)a;
    const char *str_b = *(const char **)b;
    return strcmp(str_a, str_b);
}

/* Atualiza a estrutura local da cadeia e reinstala o watcher. */
static void chain_watcher(zhandle_t *zh, int type, int state, const char *path, void *watcher_ctx) {
    if(state != ZOO_CONNECTED_STATE) return;
    if (type != ZOO_CHILD_EVENT) return;
    if (strcmp(path, CHAIN_ROOT) != 0) return;

    struct chain_info *info = (struct chain_info *) watcher_ctx;
    if(!info) return;

    // Atualiza chain
    if (zk_chain_refresh(zh, info) != 0) {
        fprintf(stderr, "Watcher: falha ao atualizar chain (zk_chain_refresh).\n");
        return;
    }        
    
    // Reinstala watcher
    if (zk_chain_install_watcher(zh, info) == 0) {
        printf("[Watcher] Atualização na chain.\n");
    }

    // Notifica quem registou callback
    if (chain_update_cb) {
        chain_update_cb(zh, info);
    }
}

/* Garante que o nó raiz /chain existe no ZooKeeper. */
int zk_chain_create_root(zhandle_t *zh) {
    int exists = zoo_exists(zh, CHAIN_ROOT, 0, NULL);
    if (exists == ZNONODE) {
        int ret = zk_create_node(zh, CHAIN_ROOT, "", 0, NULL, 0);
        if (ret != 0) {
            fprintf(stderr, "Erro ao criar %s: %d\n", CHAIN_ROOT, ret);
            return -1;
        }
    }
    return 0;
}

/* Adiciona o servidor atual à cadeia. */
int zk_chain_join(zhandle_t *zh, struct chain_info *info, const char *server_info) {
    memset(info, 0, sizeof(*info));
    pthread_mutex_init(&info->lock, NULL);

    char new_path[128];
    int ret = zk_create_node(zh, CHAIN_ROOT "/node_", server_info, ZOO_EPHEMERAL | ZOO_SEQUENCE, new_path, sizeof(new_path));
    if (ret != 0) {
        fprintf(stderr, "Erro ao criar node sequencial: %d\n", ret);
        return -1;
    }
    info->my_path = strdup(new_path);
    return zk_chain_refresh(zh, info);
}

/* Verifica se já existe IP:porto na chain*/
int zk_chain_has_addr(zhandle_t *zh, const char *ip_port) {
    struct String_vector children;
    if (zk_get_children(zh, "/chain", &children) != 0) return 0;
    for (int i = 0; i < children.count; i++) {
        char path[128];
        snprintf(path, sizeof(path), "/chain/%s", children.data[i]);
        char *data = NULL;
        if (zk_get_node(zh, path, &data) == 0 && data) {
            if (strcmp(data, ip_port) == 0) {
                free(data);
                deallocate_String_vector(&children);
                return 1;
            }
            free(data);
        }
    }
    deallocate_String_vector(&children);
    return 0;
}

/* Instala um watcher nos filhos de /chain. */
int zk_chain_install_watcher(zhandle_t *zh, struct chain_info *info) {
    return zk_watch_children(zh, CHAIN_ROOT, chain_watcher, info);
}

/* Liberta toda a memória alocada pela estrutura chain_info. */
void zk_chain_free(struct chain_info *info) {
    if (!info) return;
    pthread_mutex_lock(&info->lock);

    free(info->my_path);
    free(info->prev);
    free(info->next);

    for (int i = 0; i < info->num_children; i++) {
        free(info->children[i]);
    }
    free(info->children);
    info->my_path = NULL;
    info->prev = NULL;
    info->next = NULL;
    info->children = NULL;
    info->num_children = 0;

    pthread_mutex_unlock(&info->lock);
    pthread_mutex_destroy(&info->lock);
}

/* Atualiza a estrutura local da cadeia. */
int zk_chain_refresh(zhandle_t *zh, struct chain_info *info) {
    pthread_mutex_lock(&info->lock);

    // Obtém os filhos de /chain
    struct String_vector children;
    if(zk_get_children(zh, CHAIN_ROOT, &children) != 0) {
        pthread_mutex_unlock(&info->lock);
        return -1;
    }

    // Limpa as strings da /chain antiga
    free_chain_children(info);

    // Atualiza a /cahin e copia os filhos
    info->num_children = children.count;
    if (children.count > 0) {
        info->children = calloc(children.count, sizeof(char*));
        if (!info->children) {
            deallocate_String_vector(&children);
            pthread_mutex_unlock(&info->lock);
            return -1;
        }
        for (int i = 0; i < children.count; i++) {
            info->children[i] = strdup(children.data[i]);
        }
    } else {
        info->children = NULL;
    }
    deallocate_String_vector(&children);

    // Ordena a /chain
    if(info->num_children > 1) {
        qsort(info->children, info->num_children, sizeof(char*), cmp_str);
    }

    // Guarda o caminho do seu Predecessor e Sucessor
    update_prev_next(info);

    pthread_mutex_unlock(&info->lock);
    return 0;
}

/* Liberta a memória da lista de filhos da cadeia guardada em chain_info. */
void free_chain_children(struct chain_info *info) {
    free(info->prev); info->prev = NULL;
    free(info->next); info->next = NULL;
    if (info->children) {
        for (int i = 0; i < info->num_children; i++) {
            free(info->children[i]);
        }
        free(info->children);
        info->children = NULL;
    }
    info->num_children = 0;
}

/* Atualiza os ponteiros para antecessor (prev) e sucessor (next) do servidor atual. */
void update_prev_next(struct chain_info *info) {
    if (info->prev) { free(info->prev); info->prev = NULL; }
    if (info->next) { free(info->next); info->next = NULL; }

    const char *my_name = NULL;
    if (info->my_path) {
        const char *slash = strrchr(info->my_path, '/');
        my_name = slash ? slash + 1 : info->my_path;
    }

    int my_idx = -1;
    for (int i = 0; i < info->num_children; i++) {
        if (my_name && strcmp(info->children[i], my_name) == 0) {
            my_idx = i;
            break;
        }
    }

    if (my_idx != -1) {
        if (my_idx > 0) {
            char buf[128];
            snprintf(buf, sizeof(buf), "%s/%s", CHAIN_ROOT, info->children[my_idx - 1]);
            info->prev = strdup(buf);
        }
        if (my_idx < info->num_children - 1) {
            char buf[128];
            snprintf(buf, sizeof(buf), "%s/%s", CHAIN_ROOT, info->children[my_idx + 1]);
            info->next = strdup(buf);
        }
    } else {
        info->prev = NULL;
        info->next = NULL;
    }
}