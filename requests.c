#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"

char *compute_get_request(char *host, char *url, char *query_params,
                            char **cookies, int cookies_count, char *auth)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    if (query_params != NULL) {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "GET %s HTTP/1.1", url);
    }
    compute_message(message, line);

    memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line); 

    if (cookies != NULL) {
        memset(line, 0, LINELEN);
       strcpy(line, "Cookie:");
       for (int i = 0; i < cookies_count - 1; i++) {
            strcat(line, " ");
            strcat(line, cookies[i]);
            strcat(line, ";");
       }
       strcat(line, " ");
       strcat(line, cookies[cookies_count - 1]);
       compute_message(message, line);
    }
    if (auth != NULL) {
        memset(line, 0, LINELEN);
        strcpy(line, "Authorization: Bearer ");
        strcat(line, auth);
        compute_message(message, line);
    }
    compute_message(message, "");
    free(line);
    return message;
}

char *compute_post_request(char *host, char *url, char* content_type, char **body_data,
                            int body_data_fields_count, char **cookies, int cookies_count, char *auth)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);
    
    memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    int size = 0;
    if (body_data != NULL) {
        for (int i = 0; i < body_data_fields_count; i++) {
            size += strlen(body_data[i]);
        }
    }
    sprintf(line, "Content-Length: %d", size);
    compute_message(message, line);
    sprintf(line, "Content-Type: %s", content_type);
    compute_message(message, line);

    if (cookies != NULL) {
        strcpy(line, "Cookie:");
        for (int i = 0; i < cookies_count - 1; i++) {
            strcat(line, " ");
            strcat(line, cookies[i]);
            strcat(line, ";");
        }
        strcat(line, " ");
        strcat(line, cookies[cookies_count - 1]);
        compute_message(message, line);
    }
    if (auth != NULL) {
        memset(line, 0, LINELEN);
        strcpy(line, "Authorization: Bearer ");
        strcat(line, auth);
        compute_message(message, line);
    }
    compute_message(message, "");

    memset(line, 0, LINELEN);
    if (body_data != NULL) {
        sprintf(line, "%s", body_data[0]);
        for (int i = 1; i < body_data_fields_count; i++) {
            strcat(line, "&");
            strcat(line, body_data[i]);
        }
        strcat(message, line);
    }

    free(line);
    return message;
}

char *compute_delete_request(char *host, char *url, char *query_params, char *auth)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    if (query_params != NULL) {
        sprintf(line, "DELETE %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "DELETE %s HTTP/1.1", url);
    }
    compute_message(message, line);

    memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line); 
    
    if (auth != NULL) {
        memset(line, 0, LINELEN);
        strcpy(line, "Authorization: Bearer ");
        strcat(line, auth);
        compute_message(message, line);
    }
    compute_message(message, "");
    free(line);
    return message;
}
