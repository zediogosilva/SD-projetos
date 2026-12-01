/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#include "client_stub.h"
#include "client_stub-private.h"
#include "zk_clientview-private.h"

struct rlist_t *rlist_head = NULL;
struct rlist_t *rlist_tail = NULL;

struct zk_clientview *zk_view = NULL;

void handle_sigint(int sig) {
    (void)sig;
    if (rlist_head) rlist_disconnect(rlist_head);
    if (rlist_tail && rlist_head != rlist_tail) rlist_disconnect(rlist_tail);
    if (zk_view) zk_clientview_destroy(zk_view);
    exit(0);
}

static void chain_update(void *ctx, const char *new_head, const char *new_tail) {
    (void)ctx;
    // Head
    if (rlist_head) {
        char current_head[256];
        snprintf(current_head, sizeof(current_head), "%s:%d",
                 rlist_head->server_address, rlist_head->server_port);
        if (strcmp(current_head, new_head) != 0) {
            rlist_disconnect(rlist_head);
            rlist_head = rlist_connect((char *)new_head);
        }
    } else {
        rlist_head = rlist_connect((char *)new_head);
    }

    // Tail
    if (strcmp(new_head, new_tail) == 0) {
        rlist_tail = rlist_head;
    } else {
        if (rlist_tail == rlist_head) rlist_tail = NULL;
        if (rlist_tail) {
            char current_tail[256];
            snprintf(current_tail, sizeof(current_tail), "%s:%d",
                     rlist_tail->server_address, rlist_tail->server_port);
            if (strcmp(current_tail, new_tail) != 0) {
                rlist_disconnect(rlist_tail);
                rlist_tail = rlist_connect((char *)new_tail);
            }
        } else {
            rlist_tail = rlist_connect((char *)new_tail);
        }
    }
    printf("[Watcher] Cliente reconectado: head=%s tail=%s\n", new_head, new_tail);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Argumentos inválidos!\n");
        printf("Uso: ./binary/my_list_client <IP:zookeeper_port>\n");
        return -1;
    }
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, handle_sigint);

    // Verifica se o formato é IP:port
    char *sep = strchr(argv[1], ':');
    if (sep == NULL) {
        printf("Formato inválido! Use: zookeeper_host:port\n");
        return -1;
    }

    // Liga-se ao ZooKeeper
    zk_view = zk_clientview_init(argv[1]);
    if (!zk_view) {
        printf("Erro ao conectar ao ZooKeeper\n");
        return -1;
    }
    zk_clientview_set_update(zk_view, chain_update, NULL);

    rlist_head = rlist_connect(zk_view->head_server);
    if (rlist_head == NULL) {
        printf("Erro ao conectar o servidor head\n");
        return -1;
    }
    if (strcmp(zk_view->head_server, zk_view->tail_server) == 0) {
        rlist_tail = rlist_head;
    } else {
        rlist_tail = rlist_connect(zk_view->tail_server);
        if (rlist_tail == NULL) {
            printf("Erro ao conectar o servidor tail\n");
            return -1;
        }
    }
    
    printf("Ligação estabelecida!\n");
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
    printf("Command: ");
    
    char command[256];
    while (fgets(command, sizeof(command), stdin) != NULL) {
        command[strcspn(command, "\n")] = 0;
        // Comando add
        if (strncmp(command, "add ", 4) == 0) {
            char modelo[64];
            int ano, marca, combustivel;
            float preco;

            // Extrai os argumentos
            int n = sscanf(command + 4, "%63s %d %f %d %d", modelo, &ano, &preco, &marca, &combustivel);
            if (n != 5 || ano > 2025|| marca < 0 || marca > 4 || combustivel < 0 || combustivel > 3) {
                printf("Uso: add <modelo> <ano> <preco> <marca:0-4> <combustivel:0-3>\n");
            } else {
                struct data_t car;
                car.modelo = modelo;
                car.ano = ano;
                car.preco = preco;
                car.marca = marca;
                car.combustivel = combustivel;

                int res = rlist_add(rlist_head, &car);
                if (res == 0) {
                    printf("Carro adicionado com sucesso.\n");
                } else {
                    printf("Erro ao adicionar carro!\n");
                }
            }
        } 
        // Comando remove
        else if (strncmp(command, "remove ", 7) == 0) {
            char modelo[64];
            int n = sscanf(command + 7, "%63s", modelo);
            if (n != 1) {
                printf("Uso: remove <modelo>\n");
            } else {
                int res = rlist_remove_by_model(rlist_head, modelo);
                if (res == 0)
                    printf("Carro removido.\n");
                else if (res == 1)
                    printf("Carro não encontrado.\n");
                else
                    printf("Erro ao remover carro.\n");
            }
        }
        // Comando get_by_marca
        else if (strncmp(command, "get_by_marca ", 13) == 0) {
            int marca;
            int n = sscanf(command + 13, "%d", &marca);
            if (n != 1 || marca < 0 || marca > 4) {
                printf("Uso: get_by_marca <marca:0-4>\n");
            } else {
                struct data_t *car = rlist_get_by_marca(rlist_tail, marca);
                if (car == NULL) {
                    printf("Nenhum carro da marca: %d.\n", marca);
                } else {
                    printf("Modelo: %s\n Ano: %d\n Preço: %.2f\n Marca: %d\n Combustível: %d\n",
                           car->modelo, car->ano, car->preco,
                           car->marca, car->combustivel);
                    data_destroy(car);
                }
            }
        }
        // Comando get_by_year
        else if (strncmp(command, "get_by_year ", 12) == 0) {
            int year;
            int n = sscanf(command + 12, "%d", &year);
            if (n != 1) {
                printf("Uso: get_by_year <ano>\n");
            } else {
                struct data_t **cars = rlist_get_by_year(rlist_tail, year);
                if (cars == NULL || cars[0] == NULL) {
                    printf("Nenhum carro encontrado do ano %d.\n", year);
                } else {
                    for (int i = 0; cars[i] != NULL; i++) {
                        printf("Modelo: %s\n Ano: %d\n Preço: %.2f\n Marca: %d\n Combustível: %d\n",
                            cars[i]->modelo, cars[i]->ano, cars[i]->preco,
                            cars[i]->marca, cars[i]->combustivel);
                        data_destroy(cars[i]);
                    }
                    free(cars);
                }
            }
        }
        // Comando list_ordered_by_year
        else if (strcmp(command, "get_list_ordered_by_year") == 0) {
            // Ordena a lista no servidor
            rlist_order_by_year(rlist_tail);
        }
        // Comando size
        else if (strcmp(command, "size") == 0) {
            int size = rlist_size(rlist_tail);
            if (size < 0) {
                printf("Erro ao obter tamanho da lista.\n");
            } else {
                printf("List size: %d\n", size);
            }
        }
        // Comando get_model_list
        else if (strcmp(command, "get_model_list") == 0) {
            char **models = rlist_get_model_list(rlist_tail);
            if (models == NULL) {
                printf("Erro ao obter lista de modelos.\n");
            } else {
                for (int i = 0; models[i] != NULL; i++) {
                    int repetido = 0;
                    for (int j = 0; j < i; j++) {
                        if (strcmp(models[i], models[j]) == 0) {
                            repetido = 1;
                            break;
                        }
                    }
                    if (!repetido) {
                        printf("Modelo: %s\n", models[i]);
                    }
                }
                rlist_free_model_list(models);
            }
        }
        // Comando help
        else if (strcmp(command, "help") == 0) {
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
        } 
        // Comando quit
        else if (strcmp(command, "quit") == 0) {
            break;
        } else {
            printf("Comando inválido. Escreve'help' para ajuda.\n");
        }
        printf("Command: ");
    }
    if (rlist_head) rlist_disconnect(rlist_head);
    if (rlist_tail && rlist_head != rlist_tail) rlist_disconnect(rlist_tail);
    if (zk_view) zk_clientview_destroy(zk_view);
    return 0;
}