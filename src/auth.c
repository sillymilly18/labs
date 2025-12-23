#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "auth_repo.h"
#include "auth.h"

int auth_register(const char *users_filename, char *out_username, size_t out_size) {
    char username[50];
    char pass[256], pass2[256];

    printf("Введите логин: ");
    scanf("%49s", username);

    if (find_user(users_filename, username, NULL)) {
        printf("Пользователь уже существует!\n");
        return 0;
    }

    printf("Введите пароль: ");
    scanf("%255s", pass);

    printf("Повторите пароль: ");
    scanf("%255s", pass2);

    if (strcmp(pass, pass2) != 0) {
        printf("Пароли не совпадают!\n");
        return 0;
    }

    static int seeded = 0;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }

    User u;
    memset(&u, 0, sizeof(u));
    snprintf(u.username, sizeof(u.username), "%s", username);
    u.mefedron = (unsigned int)rand();
    u.password_hash = simple_hash(pass, u.mefedron);

    if (!add_user(users_filename, &u)) {
        printf("Ошибка сохранения пользователя!\n");
        return 0;
    }

    if (out_username && out_size > 0) {
        strncpy(out_username, username, out_size - 1);
        out_username[out_size - 1] = '\0';
    }

    printf("Регистрация успешна!\n");
    return 1;
}

int auth_login(const char *users_filename, char *out_username, size_t out_size) {
    char username[50];
    char pass[256];

    printf("Введите логин: ");
    scanf("%49s", username);

    User u;
    if (!find_user(users_filename, username, &u)) {
        printf("Пользователь не найден!\n");
        return 0;
    }

    printf("Введите пароль: ");
    scanf("%255s", pass);

    if (simple_hash(pass, u.mefedron) != u.password_hash) {
        printf("Неверный пароль!\n");
        return 0;
    }

    if (out_username && out_size > 0) {
        strncpy(out_username, username, out_size - 1);
        out_username[out_size - 1] = '\0';
    }

    printf("Добро пожаловать, %s!\n", username);
    return 1;
}

unsigned int simple_hash(const char *password, unsigned int salt) {
    unsigned int hash = salt;

    for (int i = 0; password[i] != '\0'; ++i) {
        hash = (hash << 3) | (hash >> 29);
        hash ^= (unsigned char)password[i];
    }

    return hash;
}