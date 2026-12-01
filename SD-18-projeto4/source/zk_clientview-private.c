/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "zk_clientview-private.h"
#include "zk_generic-private.h"

/* Função de comparação para ordenar strings lexicograficamente. */
int cmp_str(const void *a, const void *b) {
    const char *stringA = *(const char **)a;
    const char *stringB = *(const char **)b;
    return strcmp(stringA, stringB);
}

/* Atualiza head/tail e reinstala o watcher quando há mudanças na cadeia. */
static void chain_watcher(zhandle_t *zh, int type, int state, const char *path, void *ctx) {
    struct zk_clientview *cv = (struct zk_clientview *)ctx;
    if (state == ZOO_CONNECTED_STATE) {
        ((zk_user_t *)&cv->user)->connected = 1;
        if (type == ZOO_CHILD_EVENT) {
            char *head_addr = NULL;
            zk_clientview_get_head(cv, &head_addr);
            if (head_addr) {
                strncpy(cv->head_server, head_addr, sizeof(cv->head_server) - 1);
                cv->head_server[sizeof(cv->head_server) - 1] = '\0';
                free(head_addr);
            }

            char *tail_addr = NULL;
            zk_clientview_get_tail(cv, &tail_addr);
            if (tail_addr) {
                strncpy(cv->tail_server, tail_addr, sizeof(cv->tail_server) - 1);
                cv->tail_server[sizeof(cv->tail_server) - 1] = '\0';
                free(tail_addr);
            }
            zk_clientview_watch_chain(cv);
            printf("\n[Watcher] Atualização da head/tail para o cliente.\n");

            if (cv->update) {
                cv->update(cv->update_ctx, cv->head_server, cv->tail_server);
            }
            printf("Comandos disponíveis:\n");
            printf("  add <modelo> <ano> <preco> <marca:0-4> <combustivel:0-3>\n");
            printf("  remove <modelo>\n");
            printf("  get_by_marca <marca:0-4>\n");
            printf("  get_by_year <ano>\n");
            printf("  get_list_ordered_by_year\n");
            printf("  size\n");
            printf("  get_model_list\n");
            printf("  help\n");
            printf("  quit\n");
            printf("Command: \n");
        }
    }
}

/* Inicializa a visão do cliente e instala o watcher. */
struct zk_clientview *zk_clientview_init(const char *zk_addr) {
    struct zk_clientview *cv = calloc(1, sizeof(*cv));
    if (!cv) return NULL;

    zk_user_t user;
    if(zk_init(&user, zk_addr, chain_watcher) != 0) {
        free(cv);
        return NULL;
    }
    cv->user = user;

    char *head_addr = NULL;
    zk_clientview_get_head(cv, &head_addr);
    if (head_addr) {
        strncpy(cv->head_server, head_addr, sizeof(cv->head_server) - 1);
        cv->head_server[sizeof(cv->head_server) - 1] = '\0';
        free(head_addr);
    }

    char *tail_addr = NULL;
    zk_clientview_get_tail(cv, &tail_addr);
    if (tail_addr) {
        strncpy(cv->tail_server, tail_addr, sizeof(cv->tail_server) - 1);
        cv->tail_server[sizeof(cv->tail_server) - 1] = '\0';
        free(tail_addr);
    }
    zk_clientview_watch_chain(cv);    

    return cv;
}

/* Liberta recursos e fecha a ligação ao ZooKeeper. */
void zk_clientview_destroy(struct zk_clientview *cv) {
    if (!cv) return;
    zk_close(&cv->user);
    free(cv);
}

/* Obtém o endereço do servidor head atual. */
int zk_clientview_get_head(struct zk_clientview *cv, char **out) {
    struct String_vector children;

    // Obtém os filhos de /chain e ordena-os
    zk_get_children(cv->user.zh, "/chain", &children);

    if (children.count == 0) {
        *out = NULL;
        deallocate_String_vector(&children);
        return -1;
    }
    qsort(children.data, children.count, sizeof(char*), cmp_str);

    // Obtém os dados do servidor head
    char path[128];
    snprintf(path, sizeof(path), "/chain/%s", children.data[0]);
    int ret = zk_get_node(cv->user.zh, path, out);

    deallocate_String_vector(&children);
    return ret;
}

/* Obtém o endereço do servidor tail atual. */
int zk_clientview_get_tail(struct zk_clientview *cv, char **out) {
    struct String_vector children;

    // Obtém os filhos de /chain e ordena-os
    zk_get_children(cv->user.zh, "/chain", &children);

    if (children.count == 0) {
        *out = NULL;
        deallocate_String_vector(&children);
        return -1;
    }
    qsort(children.data, children.count, sizeof(char*), cmp_str);
    
    // Obtém os dados do servidor tail
    char path[128];
    snprintf(path, sizeof(path), "/chain/%s", children.data[children.count - 1]);
    int ret = zk_get_node(cv->user.zh, path, out);

    deallocate_String_vector(&children);
    return ret;
}

/* Instala o watcher nos filhos de /chain. */
int zk_clientview_watch_chain(struct zk_clientview *cv) {
    return zk_watch_children(cv->user.zh, "/chain", chain_watcher, cv);
}


void zk_clientview_set_update(struct zk_clientview *cv, void (*cb)(void*, const char*, const char*), void *ctx) {
    if (!cv) return;
    cv->update = cb;
    cv->update_ctx = ctx;
}