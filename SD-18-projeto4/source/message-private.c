/* Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#include "message-private.h"

/* Envia todos os bytes do buffer para o socket */
int write_all(int sock, void *buf, int len) {
    size_t total = 0;
    char *ptr = buf;

    while (len > 0) {
        ssize_t res = write(sock, ptr, len);
        if (res < 0) {
            if (errno == EINTR) continue;
            perror("erro no write");
            return -1;
        }
        if (res == 0) return total;
        ptr += res;
        len -= res;
        total += res;
    }
    return (ssize_t)total;
}

/* Lê todos os bytes do socket para o buffer */
int read_all(int sock, void *buf, int len) {
    int total = 0;
    char *ptr = buf;

    while (total < len) {
        ssize_t res = read(sock, ptr + total, len - total);
        if (res > 0) {
            total += (ssize_t)res;
        } else if (res == 0) {
            break;
        } else {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) return -1;
            perror("erro no read");
            return -1;
        }
    }
    return (ssize_t)total;
}