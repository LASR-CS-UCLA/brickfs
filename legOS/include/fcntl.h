#ifndef __fcntl_h__
#define __fcntl_h__

#define O_RDONLY 2
#define O_WRONLY 1
#define O_RDWR   3

#define O_CREAT  4
#define O_TRUNC  8
#define O_APPEND 16

typedef size_t int;
typedef ssize_t size_t;

int open(const char* pathname, int flags);
int close(int fd);

ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);


#endif//__fcntl_h__
