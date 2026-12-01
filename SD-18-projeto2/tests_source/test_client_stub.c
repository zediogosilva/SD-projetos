#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "client_stub.h"
#include "data.h"

int main() {
    struct rlist_t *rlist = rlist_connect("127.0.0.1:1024");
    if (rlist == NULL) {
        printf("Erro ao conectar ao servidor!\n");
        return 1;
    }
    printf("Ligação estabelecida!\n");

    // Adiciona 4 carros
    struct data_t *cars[4];
    cars[0] = data_create(2003, 30000, 0, "mito", 1);
    cars[1] = data_create(2010, 25000, 1, "fiesta", 2);
    cars[2] = data_create(2015, 40000, 2, "audi", 0);
    cars[3] = data_create(2003, 32000, 0, "mito", 3); // modelo repetido, ano diferente

    for (int i = 0; i < 4; i++) {
        int add_res = rlist_add(rlist, cars[i]);
        printf("rlist_add[%d]: %s\n", i, add_res == 0 ? "sucesso" : "erro");
        data_destroy(cars[i]);
    }

    // Tamanho da lista
    int size = rlist_size(rlist);
    printf("rlist_size: %d\n", size);

    // Busca por marca
    struct data_t *car_marca = rlist_get_by_marca(rlist, 0);
    if (car_marca) {
        printf("rlist_get_by_marca: modelo=%s, ano=%d\n", car_marca->modelo, car_marca->ano);
        data_destroy(car_marca);
    } else {
        printf("rlist_get_by_marca: nenhum carro encontrado\n");
    }

    // Busca por ano
    struct data_t **cars_ano = rlist_get_by_year(rlist, 2003);
    if (cars_ano && cars_ano[0]) {
        for (int i = 0; cars_ano[i] != NULL; i++) {
            printf("rlist_get_by_year: modelo=%s, ano=%d\n", cars_ano[i]->modelo, cars_ano[i]->ano);
            data_destroy(cars_ano[i]);
        }
        free(cars_ano);
    } else {
        printf("rlist_get_by_year: nenhum carro encontrado\n");
    }

    // Ordena lista e imprime
    printf("rlist_order_by_year:\n");
    rlist_order_by_year(rlist);

    // Lista de modelos (sem repetições)
    char **models = rlist_get_model_list(rlist);
    if (models && models[0]) {
        printf("rlist_get_model_list:\n");
        for (int i = 0; models[i] != NULL; i++) {
            int repetido = 0;
            for (int j = 0; j < i; j++) {
                if (strcmp(models[i], models[j]) == 0) {
                    repetido = 1;
                    break;
                }
            }
            if (!repetido) {
                printf("  modelo: %s\n", models[i]);
            }
        }
        rlist_free_model_list(models);
    } else {
        printf("rlist_get_model_list: nenhum modelo encontrado\n");
    }

    // Remove todos os carros pelo modelo
    const char *modelos_para_remover[] = {"mito", "fiesta", "audi"};
    for (int i = 0; i < 3; i++) {
        int rem_res = rlist_remove_by_model(rlist, modelos_para_remover[i]);
        printf("rlist_remove_by_model[%s]: %s\n", modelos_para_remover[i], rem_res == 0 ? "sucesso" : "erro");
    }

    rlist_disconnect(rlist);
    printf("Ligação fechada!\n");

    return 0;
}