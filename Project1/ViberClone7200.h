#ifndef VIBERCLONE7200
#define VIBERCLONE7200

#include <stddef.h>
#include <stdint.h>

#define DEFAULT_PORT  5555
#define MAX_MSG_LEN   (16u * 1024u * 1024u)
#define QUERY_EXIT    0

int   send_all(int fd, const void *buf, size_t n);
int   recv_all(int fd, void *buf, size_t n);
int   send_msg(int fd, const char *data, size_t len);
char *recv_msg(int fd, size_t *len);   

#endif