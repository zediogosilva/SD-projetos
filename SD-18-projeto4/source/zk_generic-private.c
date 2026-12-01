/* Grupo 18
 * Elementos:
 * Guilherme Sarreira - 61860
 * Rafael Figueiredo - 61813  
 * José Silva - 66014
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "zk_generic-private.h"

/* Atualiza o estado de ligação do utilizador. */
static void connection_watcher(zhandle_t *zh, int type, int state, const char *path, void *context) {
    zk_user_t *user = (zk_user_t *) context;

    if (type == ZOO_SESSION_EVENT) {
        if (state == ZOO_CONNECTED_STATE) {
            user->connected = 1;
        } else {
            user->connected = 0;
        }
    }
}

/* Inicializa a ligação ao ZooKeeper. */
int zk_init(zk_user_t *user, const char *host_port, watcher_fn watcher) {
    user->connected = 0;

    zoo_set_debug_level((ZooLogLevel)0);

    watcher = watcher ? watcher : connection_watcher;
    user->zh = zookeeper_init(host_port, watcher, 30000, 0, user, 0);

    if (!user->zh) {
        fprintf(stderr, "Erro: não foi possível inicializar ligação ao ZooKeeper.\n");
        return -1;
    }
    for (int i = 0; i < 30; i++) {
        if (user->connected) break;
        usleep(100000);
    }
    if (!user->connected) {
        fprintf(stderr, "Erro: ligação ao ZooKeeper não estabelecida.\n");
        return -1;
    }
    return 0;
}

/* Fecha a ligação ao ZooKeeper. */
void zk_close(zk_user_t *user) {
    if (user->zh) {
        zookeeper_close(user->zh);
        user->zh = NULL;
    }
    user->connected = 0;
}

/* Cria um novo ZNode no ZooKeeper. */
int zk_create_node(zhandle_t *zh, const char *path, const char *data, int flags, char *out_path, int out_size) {
    struct ACL_vector acl = ZOO_OPEN_ACL_UNSAFE;
    int ret = zoo_create(zh, path, data, data ? (int)strlen(data) : -1, 
                         &acl, flags, out_path, (int)out_size);

    if (ret != ZOK) {
        fprintf(stderr, "Erro a criar o ZNode %s: %d\n", path, ret);
        return -1;
    }
    return 0;
}

/* Lê o valor de um ZNode do ZooKeeper. */
int zk_get_node(zhandle_t *zh, const char *path, char **data_out) {
    char buffer[1024*1024];
    int buflen = sizeof(buffer);
    struct Stat stat;

    int ret = zoo_get(zh, path, 0, buffer, &buflen, &stat);
    if (ret != ZOK) {
        fprintf(stderr, "Erro ao ler o ZNode %s\n", path);
        return -1;
    }
    *data_out = malloc(buflen + 1);
    memcpy(*data_out, buffer, buflen);
    (*data_out)[buflen] = '\0';

    return 0;
}

/* Altera o valor de um ZNode no ZooKeeper. */
int zk_set_node(zhandle_t *zh, const char *path, const char *value) {
    int ret = zoo_set(zh, path, value, strlen(value), -1);
    if (ret != ZOK) {
        fprintf(stderr, "Erro em alterar o valor de ZNode %s\n", path);
        return -1;
    }
    return 0;
}

/* Obtém a lista de filhos de um ZNode no ZooKeeper. */
int zk_get_children(zhandle_t *zh, const char *path, struct String_vector *children_out) {
    int ret = zoo_get_children(zh, path, 0, children_out);
    if (ret != ZOK) {
        fprintf(stderr, "Erro ao obter filhos de %s: %d\n", path, ret);
        deallocate_String_vector(children_out);
        return -1;
    }
    return 0;
}

/* Instala um watcher sobre alterações dos filhos de um ZNode. */
int zk_watch_children(zhandle_t *zh, const char *path, watcher_fn watcher, void *context) {
    struct String_vector children;
    int ret = zoo_wget_children(zh, path, watcher, context, &children);
    deallocate_String_vector(&children);
    if (ret != ZOK) {
        fprintf(stderr, "Erro ao instalar watcher em %s: %d\n", path, ret);
        return ret;
    }
    return 0;
}