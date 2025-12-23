cmake_minimum_required(VERSION 3.16)
project(crm_light C)

set(CMAKE_C_STANDARD 11)

# Подключаем папку include/
include_directories(include)

# Указываем все .c файлы проекта
add_executable(crm_light
        src/main.c
        src/input.c
        src/utils.c
        src/console.c

        src/repository/client.c
        src/repository/deal.c
        src/repository/file.c
        src/repository/auth_repo.c

        src/repository/session.c
        src/auth.c
        src/repository/user_files.c
        include/parser.h
        src/repository/parser.c
        include/serializer.h
        include/validator.h
        src/repository/validator.c
        include/data_adapter.h
        src/repository/data_adapter.c
        src/repository/serializer.c
        src/repository/json_reader.c
        src/repository/json_writer.c
        include/json_writer.h
        include/json_reader.h
)
