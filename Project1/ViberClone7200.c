#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include "ViberClone7200.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0   
#endif

int send_all(int fd, const void *buf, size_t n)
{
    const char *p = buf;
    while (n > 0) {
        ssize_t w = send(fd, p, n, MSG_NOSIGNAL);
        if (w < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += w;
        n -= (size_t)w;
    }
    return 0;
}

int recv_all(int fd, void *buf, size_t n)
{
    char *p = buf;
    while (n > 0) {
        ssize_t r = recv(fd, p, n, 0);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (r == 0)
            return -1;                      /* peer closed */
        p += r;
        n -= (size_t)r;
    }
    return 0;
}

int send_msg(int fd, const char *data, size_t len)
{
    uint32_t hdr = htonl((uint32_t)len);
    if (send_all(fd, &hdr, sizeof hdr) < 0)
        return -1;
    return len ? send_all(fd, data, len) : 0;
}

char *recv_msg(int fd, size_t *len)
{
    uint32_t hdr;
    if (recv_all(fd, &hdr, sizeof hdr) < 0)
        return NULL;
    uint32_t n = ntohl(hdr);
    if (n > MAX_MSG_LEN)
        return NULL;
    char *buf = malloc((size_t)n + 1);
    if (!buf)
        return NULL;
    if (n && recv_all(fd, buf, n) < 0) {
        free(buf);
        return NULL;
    }
    buf[n] = '\0';
    if (len)
        *len = n;
    return buf;
}