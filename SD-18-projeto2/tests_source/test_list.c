#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"
#include "data.h"

int main() {
    // Teste: criar lista nula
    printf("Teste: criar lista nula\n");
    int res = list_destroy(NULL);
    printf("list_destroy(NULL): %s\n", res == -1 ? "correto" : "erro");

    // Teste: operações com lista nula
    printf("Teste: operações com lista nula\n");
    printf("list_size(NULL): %d\n", list_size(NULL));
    printf("list_add(NULL, NULL): %d\n", list_add(NULL, NULL));
    printf("list_remove_by_model(NULL, NULL): %d\n", list_remove_by_model(NULL, NULL));
    printf("list_get_by_marca(NULL, 0): %p\n", (void*)list_get_by_marca(NULL, 0));
    printf("list_get_by_year(NULL, 2000): %p\n", (void*)list_get_by_year(NULL, 2000));
    printf("list_order_by_year(NULL): %d\n", list_order_by_year(NULL));
    printf("list_get_model_list(NULL): %p\n", (void*)list_get_model_list(NULL));
    printf("list_get_all(NULL): %p\n", (void*)list_get_all(NULL));

    // Teste: criar lista vazia
    struct list_t *list = list_create();
    if (!list) {
        printf("Erro ao criar lista!\n");
        return 1;
    }
    printf("Teste: lista vazia\n");
    printf("list_size: %d\n", list_size(list));
    printf("list_get_by_marca: %p\n", (void*)list_get_by_marca(list, 0));
    printf("list_get_by_year: %p\n", (void*)list_get_by_year(list, 2000));
    printf("list_order_by_year: %d\n", list_order_by_year(list));
    char **models_vazia = list_get_model_list(list);
    printf("list_get_model_list: %p\n", (void*)models_vazia);
    if (models_vazia) {
        list_free_model_list(models_vazia);
    }
    printf("list_get_all: %p\n", (void*)list_get_all(list));
    printf("list_remove_by_model: %d\n", list_remove_by_model(list, "inexistente"));

    // Teste: adicionar carros
    struct data_t *car1 = data_create(2003, 30000, 0, "mito", 1);
    struct data_t *car2 = data_create(2010, 25000, 1, "fiesta", 2);
    struct data_t *car3 = data_create(2015, 40000, 2, "audi", 0);
    struct data_t *car4 = data_create(2003, 32000, 0, "mito", 3); // modelo repetido
    struct data_t *car5 = data_create(2010, 25000, 1, "fiesta", 2); // duplicado

    printf("Adicionar carros...\n");
    list_add(list, car1);
    list_add(list, car2);
    list_add(list, car3);
    list_add(list, car4);
    list_add(list, car5);

    data_destroy(car1);
    data_destroy(car2);
    data_destroy(car3);
    data_destroy(car4);
    data_destroy(car5);

    // Teste: tamanho da lista
    printf("list_size: %d\n", list_size(list));

    // Teste: buscar por marca (existente e inexistente)
    struct data_t *marca_car = list_get_by_marca(list, 0);
    if (marca_car)
        printf("list_get_by_marca (0): modelo=%s, ano=%d\n", marca_car->modelo, marca_car->ano);
    else
        printf("list_get_by_marca (0): nenhum carro\n");

    struct data_t *marca_car2 = list_get_by_marca(list, 99);
    printf("list_get_by_marca (99): %p\n", (void*)marca_car2);

    // Teste: buscar por ano (existente e inexistente)
    struct data_t **cars_ano = list_get_by_year(list, 2003);
    if (cars_ano) {
        for (int i = 0; cars_ano[i] != NULL; i++) {
            printf("list_get_by_year (2003): modelo=%s, ano=%d\n", cars_ano[i]->modelo, cars_ano[i]->ano);
        }
        free(cars_ano);
    } else {
        printf("list_get_by_year (2003): nenhum carro\n");
    }

    struct data_t **cars_ano2 = list_get_by_year(list, 1999);
    printf("list_get_by_year (1999): %p\n", (void*)cars_ano2);

    // Teste: ordenar lista
    printf("list_order_by_year: %d\n", list_order_by_year(list));

    // Teste: lista de modelos (com repetidos)
    char **models = list_get_model_list(list);
    if (models) {
        printf("list_get_model_list:\n");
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
        list_free_model_list(models);
    }

    // Teste: lista de todos os carros
    struct data_t **all_cars = list_get_all(list);
    if (all_cars) {
        printf("list_get_all:\n");
        for (int i = 0; all_cars[i] != NULL; i++) {
            printf("  modelo: %s, ano: %d\n", all_cars[i]->modelo, all_cars[i]->ano);
        }
        free(all_cars);
    }

    // Teste: remover modelo existente e inexistente
    printf("list_remove_by_model (mito): %d\n", list_remove_by_model(list, "mito"));
    printf("list_remove_by_model (inexistente): %d\n", list_remove_by_model(list, "inexistente"));
    printf("list_size após remoções: %d\n", list_size(list));

    // Teste: remover todos os carros
    while (list_size(list) > 0) {
        struct data_t **todos = list_get_all(list);
        if (todos && todos[0]) {
            list_remove_by_model(list, todos[0]->modelo);
            free(todos);
        } else {
            break;
        }
    }
    printf("list_size após remover todos: %d\n", list_size(list));

    // Teste: destruir lista
    printf("list_destroy: %d\n", list_destroy(list));

    return 0;
}