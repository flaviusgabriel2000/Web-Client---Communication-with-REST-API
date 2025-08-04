#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"
#include "ctype.h"
#include "parson.h"

int valid_credential_format(char *credential) {
    if (strlen(credential) == 0) {
        return 0;
    }
    for (int i = 0; i < strlen(credential); i++) {
        if (isspace(credential[i])) {
            return 0;
        }
    }
    return 1;
}

void register_user(int sockfd, char *username, char *password, char **data, int fields_count) {
    char *message, *response, *ret;
    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    char *serialized_string = NULL;
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);
    serialized_string = json_serialize_to_string_pretty(root_value);

    memset(data[0], 0, DATA_FIELD_LEN);
    strcpy(data[0], serialized_string);
    json_free_serialized_string(serialized_string);
    json_value_free(root_value);

    message = compute_post_request("34.241.4.235", "/api/v1/tema/auth/register", "application/json", data, fields_count, NULL, 0, NULL);
    send_to_server(sockfd, message);
    free(message);

    response = receive_from_server(sockfd);
    ret = strstr(response, "is taken!");
    if (ret) {
        printf("The username %s is taken! Re-enter the register command and try a different one.\n", username);
        free(response);
        return;
    }
    ret = NULL;
    ret = strstr(response, "429 Too Many Requests");
    if (ret) {
        printf("Server is busy! Try again later.\n");
        free(response);
        return;
    }
    printf("Your account has been successfully registered!\n");
    free(response);
}

char* login_user(int sockfd, char *username, char *password, char **data, int fields_count) {
    char *message, *response, *ret;
    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    char *serialized_string = NULL;
    json_object_set_string(root_object, "username", username);
    json_object_set_string(root_object, "password", password);
    serialized_string = json_serialize_to_string_pretty(root_value);

    memset(data[0], 0, DATA_FIELD_LEN);
    strcpy(data[0], serialized_string);
    json_free_serialized_string(serialized_string);
    json_value_free(root_value);

    message = compute_post_request("34.241.4.235", "/api/v1/tema/auth/login", "application/json", data, fields_count, NULL, 0, NULL);

    send_to_server(sockfd, message);
    free(message);

    response = receive_from_server(sockfd);
    ret = strstr(response, "No account with this username!");
    if (ret) {
        printf("No account with this username! Re-enter the login command and try again.\n");
        free(response);
        return NULL;
    } 
    ret = NULL;
    ret = strstr(response, "Credentials are not good!");
    if (ret) {
        printf("Wrong password! Re-enter the login command and try again.\n");
        free(response);
        return NULL;
    }
    else {
        char *start = strstr(response, "Set-Cookie: ");
        char *end = strstr(start, ";");
        int start_len = strlen(start);
        int end_len = strlen(end);

        char *cookie = (char *)malloc(COOKIE_LEN);
        memcpy(cookie, start + strlen("Set-Cookie: "), start_len - end_len - strlen("Set-Cookie: "));
        cookie[start_len - end_len - strlen("Set-Cookie: ")] = '\0';
        printf("Successfully logged in as %s.\n", username);

        free(response);
        return cookie;
    }
}

char* request_access(int sockfd, char *cookie, char **data, int fields_count) {
    char *message, *response, *access_jwt = (char *)malloc(JWT_LEN);
    memset(data[0], 0, DATA_FIELD_LEN);
    strcpy(data[0], cookie);

    message = compute_get_request("34.241.4.235", "/api/v1/tema/library/access", NULL, data, fields_count, NULL);

    send_to_server(sockfd, message);
    free(message);
    response = receive_from_server(sockfd);
    
    char *start = strstr(response, "{\"");
    start = start + strlen("{\"token\":\"");

    strcpy(access_jwt, start);
    access_jwt[strlen(access_jwt) - strlen("\"}")] = '\0';
    free(response);

    return access_jwt;
}


void get_books(int sockfd, char *access_jwt) {
    char *message, *response;

    message = compute_get_request("34.241.4.235", "/api/v1/tema/library/books", NULL, NULL, 0, access_jwt);

    send_to_server(sockfd, message);
    free(message);
    response = receive_from_server(sockfd);
    
    char *books = strstr(response, "[{\"");
    if (books) {
        JSON_Value *root_value = json_value_init_object();
        root_value = json_parse_string(books);
        char *serialized_books = NULL;

        serialized_books = json_serialize_to_string_pretty(root_value);
        printf("%s\n", serialized_books);

        json_free_serialized_string(serialized_books);
    } else {
        printf("You don't have any books in the library.\n");
    }
    free(response);
}

void get_book_info(int sockfd, char *url, char *access_jwt) {
    char *message, *response;

    message = compute_get_request("34.241.4.235", url, NULL, NULL, 0, access_jwt);

    send_to_server(sockfd, message);
    free(message);
    response = receive_from_server(sockfd);

    char *ret = strstr(response, "No book was found!");
    if (ret) {
        printf("No book was found!\n");
        free(response);
        return;
    }
    ret = NULL;
    ret = strstr(response, "{\"");
    char book[BOOK_INFO_LEN];
    strcpy(book, ret);
    book[strlen(book) - 1] = '\0';

    JSON_Value *root_value = json_value_init_object();
    root_value = json_parse_string(book);
    char *serialized_book = NULL;

    serialized_book = json_serialize_to_string_pretty(root_value);
    printf("%s\n", serialized_book);

    json_free_serialized_string(serialized_book);
    json_value_free(root_value);
    free(response);
}

void add_book_prompt(int sockfd, char **data, int fields_count, char *field, char *access_jwt) {
    JSON_Value *root_value = json_value_init_object();
    JSON_Object *root_object = json_value_get_object(root_value);
    char *serialized_string = NULL;
    
    printf("title=");
    fgets(field, FIELD_LEN, stdin);
    field[strlen(field) - 1] = '\0';
    json_object_set_string(root_object, "title", field);
    printf("author=");
    fgets(field, FIELD_LEN, stdin);
    field[strlen(field) - 1] = '\0';
    json_object_set_string(root_object, "author", field);
    printf("genre=");
    fgets(field, FIELD_LEN, stdin);
    field[strlen(field) - 1] = '\0';
    json_object_set_string(root_object, "genre", field);
    printf("publisher=");
    fgets(field, FIELD_LEN, stdin);
    field[strlen(field) - 1] = '\0';
    json_object_set_string(root_object, "publisher", field);
    
    int page_count = 0;
    char check[FIELD_LEN];
    do {
        printf("page_count=");
        fgets(field, FIELD_LEN, stdin);
        field[strlen(field) - 1] = '\0';
        page_count = atoi(field);
        sprintf(check, "%d", page_count);
        if (page_count == 0 || strcmp(check, field)) {
            printf("Field page_count must be a nonzero number!\n");
            continue;
        }
        break;
    }while(1);
    json_object_set_string(root_object, "page_count", field);

    serialized_string = json_serialize_to_string_pretty(root_value);

    memset(data[0], 0, DATA_FIELD_LEN);
    strcpy(data[0], serialized_string);
    json_free_serialized_string(serialized_string);
    json_value_free(root_value);

    char *message, *response, *ret;
    message = compute_post_request("34.241.4.235", " /api/v1/tema/library/books", "application/json", data, fields_count, NULL, 0, access_jwt);

    send_to_server(sockfd, message);
    free(message);

    response = receive_from_server(sockfd);
    ret = strstr(response, "200 OK");
    if (ret) {
        printf("Book added successfully!\n");
    } else {
        printf("An error occured while trying to add the book.\nPossible cause: Server is busy.\nPlease try again later.\n");
    }
    free(response);
}

void delete_book(int sockfd, char *url, char *access_jwt) {
    char *message, *response, *ret;

    message = compute_delete_request("34.241.4.235", url, NULL, access_jwt);

    send_to_server(sockfd, message);
    free(message);

    response = receive_from_server(sockfd);
    ret = strstr(response, "200 OK");
    if (ret) {
        printf("Book deleted successfully!\n");
    } else {
        printf("There is no book with such id.\n");
    }
    free(response);
}

void logout_user(int sockfd, char **data, int fields_count) {
    char *message, *response, *ret;
    message = compute_get_request("34.241.4.235", "/api/v1/tema/auth/logout", NULL, data, fields_count, NULL);

    send_to_server(sockfd, message);
    free(message);

    response = receive_from_server(sockfd);
    ret = strstr(response, "200 OK");
    if (!ret) {
        printf("An error occured while logging out. Please try again later.\n");
    } else {
        printf("Logout successful.\n");
    }
    free(response);
}

int main(int argc, char *argv[]) {
    char input[INPUT_SIZE], *cookie = NULL, *access_jwt = NULL;
    char new_username[CREDENTIALS_LEN], username[CREDENTIALS_LEN], password[CREDENTIALS_LEN], url[URL_LEN];
    char book_field[FIELD_LEN];
    int sockfd, fields_count = 1, id;

    char **data = (char **)malloc(fields_count * sizeof(char *));
    for (int i = 0; i < fields_count; i++) {
        data[i] = (char *)malloc(DATA_FIELD_LEN);
    }

    sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);

    while (1) {    
        fgets(input, INPUT_SIZE, stdin);
        input[strlen(input) - 1] = '\0';
        if (!strcmp(input, "register")) {
            printf("username=");
            fgets(new_username, CREDENTIALS_LEN, stdin);
            new_username[strlen(new_username) - 1] = '\0';
            if (!valid_credential_format(new_username)) {
                printf("Username cannot contain space or must not be empty! Re-enter the register command and try again.\n");
                continue;
            }
            printf("password=");
            fgets(password, CREDENTIALS_LEN, stdin);
            password[strlen(password) - 1] = '\0';
            if (!valid_credential_format(password)) {
                printf("Password cannot contain space or must not be empty! Re-enter the register command and try again.\n");
                continue;
            }
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            register_user(sockfd, new_username, password, data, fields_count);
        }
        else if (!strcmp(input, "login")) {
            if (cookie) {
                printf("You are already logged in as %s! Please logout and re-enter the login command.\n", username);
                continue;
            }
            printf("username=");
            fgets(username, CREDENTIALS_LEN, stdin);
            username[strlen(username) - 1] = '\0';
            if (!valid_credential_format(username)) {
                printf("Username cannot contain space or must not be empty! Re-enter the login command and try again.\n");
                continue;
            }
            printf("password=");
            fgets(password, CREDENTIALS_LEN, stdin);
            password[strlen(password) - 1] = '\0';
            if (!valid_credential_format(password)) {
                printf("Password cannot contain space or must not be empty! Re-enter the login command and try again.\n");
                continue;
            }

            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            cookie = login_user(sockfd, username, password, data, fields_count);
        }
        else if (!strcmp(input, "enter_library")) {
            if (!cookie) {
                printf("You are not logged in! Please authenticate before requesting access.\n");
                continue;
            }
            if (access_jwt) {
                printf("You already have access to the library.\n");
                continue;
            }
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            access_jwt = request_access(sockfd, cookie, data, fields_count);
            printf("You now have access to the library.\n");
        }
        else if (!strcmp(input, "get_books")) {
            if (!cookie) {
                printf("You are not logged in! Please authenticate before requesting books information.\n");
                continue;
            }
            if (!access_jwt) {
                printf("You don't have access to the library! Please request access and try again.\n");
                continue;
            }
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            get_books(sockfd, access_jwt);
        }
        else if (!strcmp(input, "get_book")) {
            if (!cookie) {
                printf("You are not logged in! Please authenticate before requesting information about a book.\n");
                continue;
            }
            if (!access_jwt) {
                printf("You don't have access to the library! Please request access and try again.\n");
                continue;
            }
            printf("id=");
            scanf("%d", &id);
            sprintf(url, "/api/v1/tema/library/books/%d", id);
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            get_book_info(sockfd, url, access_jwt);
        }
        else if (!strcmp(input, "add_book")) {
            if (!cookie) {
                printf("You are not logged in! Please authenticate before trying to add a book.\n");
                continue;
            }
            if (!access_jwt) {
                printf("You don't have access to the library! Please request access and try again.\n");
                continue;
            }
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            add_book_prompt(sockfd, data, fields_count, book_field, access_jwt);
        }
        else if (!strcmp(input, "delete_book")) {
            if (!cookie) {
                printf("You are not logged in! Please authenticate before trying to add a book.\n");
                continue;
            }
            if (!access_jwt) {
                printf("You don't have access to the library! Please request access and try again.\n");
                continue;
            }
            printf("id=");
            scanf("%d", &id);
            sprintf(url, "/api/v1/tema/library/books/%d", id);
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            delete_book(sockfd, url, access_jwt);
        }
        else if (!strcmp(input, "logout")) {
            if (!cookie) {
                printf("You are not logged in to any account to perform this action.\n");
                continue;
            }
            close_connection(sockfd);
            sockfd = open_connection("34.241.4.235", 8080, AF_INET, SOCK_STREAM, 0);
            memset(data[0], 0, DATA_FIELD_LEN);
            strcpy(data[0], cookie);
            logout_user(sockfd, data, fields_count);
            free(cookie);
            cookie = NULL;
            free(access_jwt);
            access_jwt = NULL;
        }
        else if (!strcmp(input, "exit")) {
            break;
        }
    }

    free(data[0]);
    free(data);
    if (cookie) {
        free(cookie);
    }
    if (access_jwt) {
        free(access_jwt);
    }
    close_connection(sockfd);

    return 0;
}
