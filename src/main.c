#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include "client.h"
#include "file.h"
#include "console.h"
#include "input.h"
#include "deal.h"
#include "auth.h"
#include "session.h"
#include "user_files.h"

typedef enum {
    MENU_CLIENTS = 1,
    MENU_DEALS,
    MENU_FILTERS,
    MENU_SAVE_ALL,
    MENU_LOAD_ALL,
    MENU_EXIT,
} RootMenu;

static void print_root_menu() {
    printf("\n===== CRM Light =====\n");
    printf("%d) Клиенты\n",   MENU_CLIENTS);
    printf("%d) Сделки\n",    MENU_DEALS);
    printf("%d) Фильтры\n",   MENU_FILTERS);
    printf("%d) Сохранить данные\n", MENU_SAVE_ALL);
    printf("%d) Загрузить данные\n", MENU_LOAD_ALL);
    printf("%d) Выход\n",     MENU_EXIT);
}

static void filters_menu(const ClientList *clients, const DealList *deals) {
    while (true) {
        printf("\n== Фильтры ==\n");
        printf("1) Сделки клиента\n");
        printf("2) Сделки по статусу\n");
        printf("3) Назад\n");

        int ch;
        in_read_int("Выбор: ", 1, 3, &ch);

        if (ch == 1) {
            int cid;
            in_read_int("ID клиента: ", 1, 1000000000, &cid);

            client_index_by_id(clients, cid) < 0
                ? printf("Клиент не найден.\n")
                : print_client_deals(deals, cid);
        } else if (ch == 2) {
            const DealStatus st = (DealStatus)read_status();
            print_deals_by_status(deals, st);
        } else {
            return;
        }
    }
}

int main(void) {
    char username[50] = {0};

    // Списки клиентов и сделок
    ClientList clients;
    DealList   deals;

    /// ==== 1. ПРОБУЕМ ЗАГРУЗИТЬ СЕССИЮ ====
    if (load_session(username, sizeof(username))) {
        printf("Обнаружена активная сессия: %s\n", username);
        if (!in_ask_yes_no("Продолжить под этим пользователем?")) {
            clear_session();
            username[0] = 0;
        }
    }

    /// ==== 2. ЕСЛИ ПОЛЬЗОВАТЕЛЬ НЕ ЗАЛОГИНЕН — ПОКАЗЫВАЕМ МЕНЮ ====
    while (strlen(username) == 0) {
        printf("\n=== Меню входа ===\n");
        printf("1) Регистрация\n");
        printf("2) Вход\n");
        printf("0) Выход\n");

        int ch;
        in_read_int("Выбор: ", 0, 2, &ch);

        if (ch == 1) {
            if (auth_register("users.json", username, sizeof(username))) {
                save_session(username);
            }
        } else if (ch == 2) {
            if (auth_login("users.json", username, sizeof(username))) {
                save_session(username);
            }
        } else if (ch == 0) {
            printf("Завершение программы.\n");
            return 0;
        }
    }

    /// ==== 3. ПОЛУЧАЕМ ФАЙЛЫ ПОЛЬЗОВАТЕЛЯ ====
    char client_file[256];
    char deals_file[256];

    get_user_clients_file(username, client_file, sizeof(client_file));
    get_user_deals_file(username, deals_file, sizeof(deals_file));

    /// ==== 4. ИНИЦИАЛИЗАЦИЯ СПИСКОВ ====
    clients.data     = NULL;
    clients.count    = 0;
    clients.capacity = 0;
    clients.next_id  = 1;

    deals.data       = NULL;
    deals.count      = 0;
    deals.capacity   = 0;
    deals.next_id    = 1;

    /// ==== 5. ЗАГРУЖАЕМ ДАННЫЕ ЭТОГО ПОЛЬЗОВАТЕЛЯ ====
    load_clients(&clients, client_file);
    load_deals(&deals,   deals_file);

    /// ==== 6. ЗАПУСК CRM-МЕНЮ ====
    while (true) {
        print_root_menu();

        int choice;
        in_read_int("Выбор: ", 1, MENU_EXIT, &choice);

        if (choice == MENU_CLIENTS) {
            print_clients_menu(&clients, &deals);
        } else if (choice == MENU_DEALS) {
            print_deals_menu(&clients, &deals);
        } else if (choice == MENU_FILTERS) {
            filters_menu(&clients, &deals);
        } else if (choice == MENU_SAVE_ALL) {
            save_clients(&clients, client_file);
            save_deals(&deals,   deals_file);
        } else if (choice == MENU_LOAD_ALL) {
            load_clients(&clients, client_file);
            load_deals(&deals,   deals_file);
        } else if (choice == MENU_EXIT) {
            break;
        }
    }

    /// ==== 7. СОХРАНЯЕМ ПРИ ВЫХОДЕ ====
    save_clients(&clients, client_file);
    save_deals(&deals,   deals_file);

    /// ==== 8. ОЧИСТКА ====
    free_clients_list(&clients);
    free_deals_list(&deals);

    printf("До свидания, %s!\n", username);
    return 0;
}
