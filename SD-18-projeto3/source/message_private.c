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
    int total = 0;
    char *ptr = buf;

    while (len > 0) {
        int res = write(sock, ptr, len);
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
    return total;
}

/* Lê todos os bytes do socket para o buffer */
int read_all(int sock, void *buf, int len) {
    int total = 0;
    char *ptr = buf;

    while (total < len) {
        int res = read(sock, ptr + total, len - total);
        if (res < 0) {
            if (errno == EINTR)
                continue;
            perror("erro no read");
            return -1;
        }
        if (res == 0)
            break;
        total += res;
    }
    return total;
}