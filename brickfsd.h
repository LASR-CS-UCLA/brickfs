#ifndef BFS_BRICKFSD_H
#define BFS_BRICKFSD_H

#define MY_PORT  0x7

#define DEST_HOST 0x0
#define DEST_PORT 0x2
#define DEST_ADDR ( (DEST_HOST << 4) | DEST_PORT )
#define MAX_LEN 253

const char BFS_ROOT[] = "BFS_ROOT/";

// bitmasks for file creation modes
#define BFS_O_READ   (1 << 7)
#define BFS_O_WRITE  (1 << 6)
#define BFS_O_CREAT  (1 << 5)
#define BFS_O_TRUNC  (1 << 4)
#define BFS_O_APPEND (1 << 3) 

// bitmasks for seek modes
#define BFS_SEEK_SET (1 << 7)
#define BFS_SEEK_CUR (1 << 6)
#define BFS_SEEK_END (1 << 5)
#define BFS_SEEK_BCK (1 << 4)

// brickfs command codes
#define BFS_COK     0
#define BFS_CERR    1
#define BFS_COPEN   2
#define BFS_CREAD   3
#define BFS_CWRTE   4
#define BFS_CSEEK   5
#define BFS_CULNK   6
#define BFS_CMKDR   7
#define BFS_CRENM   8

// brickfs error codes
#define BFS_EOK     0
#define BFS_EIO     1
#define BFS_EISDIR  2
#define BFS_EBADF   3
#define BFS_ENOSPC  4
#define BFS_EINVAL  5
#define BFS_ENFILE  6
#define BFS_ENOENT  7
#define BFS_ENOMEM  8
#define BFS_ESQNC   9
#define BFS_EBADP   10
#define BFS_ENOSYS  11

#ifndef min
#define min(x,y) ((x) < (y)) ? (x) : (y)
#endif

#ifndef max
#define max(x,y) ((x) > (y)) ? (x) : (y)
#endif

// file struct to store state about open files
typedef struct {
  int fd;          // the local file descriptor
  int open;        // whether or not the file is currently open locally
  char* path;      // the path to the file (relative to BFS_ROOT)
  unsigned char flags;      // The BrickFS open flags
  int file_offset; // the current file offset
  int whence;      // whether the file offset is relative to the beginning or the end
} bfs_file;

#endif
