#ifndef __fcntl_h__
#define __fcntl_h__

#define O_RDONLY 0x80 
#define O_WRONLY 0x40
#define O_RDWR   0xC0

#define O_CREAT  0x20
#define O_TRUNC  0x10
#define O_APPEND 0x08

// bitmasks for seek modes
#define SEEK_SET (1 << 7)
#define SEEK_CUR (1 << 6)
#define SEEK_END (1 << 5)

#include <mem.h>

typedef int ssize_t;
typedef long int off_t;

int open(const char* pathname, int flags);
int close(int fd);

ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
off_t lseek(int fd, off_t offset, int whence);

int unlink(const char* pathname);
int close(int fd);
int rename(const char* oldpath, const char* newpath);

#endif//__fcntl_h__
