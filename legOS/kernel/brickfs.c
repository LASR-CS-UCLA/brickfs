/*! \file   brickfs.c
    \brief  Implementation of BrickFS
    \author Admarkder
*/

#define MAX_OPEN_FILES 256
#define MAX_PKT_SIZE 253
#define MAX_PAYLOAD_SIZE ( MAX_PKT_SIZE - 4 )
#define MAX_TX_RETRIES 4

#define BFS_PORT  0x2
#define DEST_HOST 0x8
#define DEST_PORT 0x7
#define DEST_ADDR ( (DEST_HOST << 4) | DEST_PORT )

#define BFS_COK     0
#define BFS_CERR    1
#define BFS_COPEN   2
#define BFS_CREAD   3
#define BFS_CWRTE   4
#define BFS_CSEEK   5
#define BFS_CULNK   6
#define BFS_CMKDR   7
#define BFS_CRENM   8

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
#define BFS_EFCKU   10
#define BFS_ENOSYS  11

// bitmasks for seek modes
#define BFS_SEEK_SET (1 << 7)
#define BFS_SEEK_CUR (1 << 6)
#define BFS_SEEK_END (1 << 5)
#define BFS_SEEK_BCK (1 << 4)

#include <fcntl.h>
#include <lnp.h>
#include <semaphore.h>
#include <string.h>
#include <tm.h>
#include <unistd.h>

sem_t bfs_semaphore;

int bfs_wake = 0;

unsigned char bfs_seq_num;

unsigned char fd_table[MAX_OPEN_FILES];
unsigned char bfs_in_buffer[MAX_PKT_SIZE];
unsigned char bfs_out_buffer[MAX_PKT_SIZE];

wakeup_t bfs_sleep(wakeup_t timeout) {
  return bfs_wake;
}

void bfs_handler(const unsigned char* data, 
		 unsigned char length, 
		 unsigned char src) {

  cputs("handl");

  // check to make sure the source is the expected endpoint
  //  if(src == DEST_ADDR) {
    memcpy(bfs_in_buffer, data, length);
    bfs_wake = 1;
    //  }

}

void bfs_init() {

  sem_init(&bfs_semaphore, 0, 1);

  // zero the file descriptor table
  memset(fd_table, 0, MAX_OPEN_FILES);

  lnp_addressing_set_handler(BFS_PORT, &bfs_handler);
  bfs_seq_num = 0;
}

int bfs_send_recv_pkt(unsigned char length) {
  int i;
  int result = 1;
  int loop = 1;

  while(loop) {
    bfs_wake = 0;
    result = 1;

    for(i=0; i < MAX_TX_RETRIES && result; ++i) {
      if(i>0) {
	sleep(1);
      }
      result = lnp_addressing_write(bfs_out_buffer, length, DEST_ADDR, 
				    BFS_PORT);
    }
    
    if(result) {
      return result;
    }

    cputs("wait ");
    wait_event(&bfs_sleep, 0);

    cputs("wake ");
    
    if (((bfs_in_buffer[0] & 0xf0)>>4) == BFS_CERR) {
      cputs("error");
      if (bfs_in_buffer[3] == BFS_ESQNC) {
	cputs("esqnc");
	  bfs_out_buffer[0] = (bfs_out_buffer[0] & 0xf0) | 
	                        bfs_in_buffer[2];
	  bfs_seq_num = (bfs_in_buffer[2] + 1)%8;
      } else {
	loop = 0;
      }
    } else {
      loop = 0;
    }
  }

  return 0;
}

unsigned char bfs_format_pkt(unsigned char command, 
			     unsigned char fd,
			     unsigned char flags,
			     unsigned char length,
			     const unsigned char* payload) {

  bfs_out_buffer[0] = ( command << 4 ) | bfs_seq_num;
  bfs_out_buffer[1] = fd;
  bfs_out_buffer[2] = flags;
  bfs_out_buffer[3] = length;
  bfs_seq_num = (bfs_seq_num + 1)%8;

  if(length && payload) {
    memcpy(bfs_out_buffer+4, payload, length);

    return length + 4;
  }

  return 4;
}

int bfs_allocate_fd(unsigned char* fd) {
  int i;

  for(i = 0; i < MAX_OPEN_FILES; i++)
    if (fd_table[i] == 0) {
      *fd = i;
      return 0;
    }

  return 1;
}

int open(const char* pathname, int flags) {

  unsigned char fd;
  unsigned char result = 0;
  unsigned char length;

  cputs("swait");
  sem_wait(&bfs_semaphore);
  cputs("sgot");

  if(bfs_allocate_fd(&fd)) {
    cputs("alocf");
    // set max_files errno
    sem_post(&bfs_semaphore);
    return -1;
  }
  cputs("alocs");

  length = bfs_format_pkt(BFS_COPEN, fd, flags, strlen(pathname), pathname);

  cputs("send ");  
  if(bfs_send_recv_pkt(length)) {
    cputs("sendf");
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }
  cputs("sends");

  result = bfs_in_buffer[0] >> 4;

  if(!result) {
    fd_table[fd] = (unsigned char)(flags);
  }

  sem_post(&bfs_semaphore);

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }
    return -1;
  }

  return fd;
}

ssize_t write(int fd, const void* buf, size_t count) {
  unsigned char result = 0;
  ssize_t bytes_sent = 0;
  size_t bytes_remaining = count;

  cputs("swait");
  sem_wait(&bfs_semaphore);
  cputs("sgot ");

  if ( (fd >= 256 || fd < 0) || !(fd_table[fd] & O_WRONLY) ) {
    sem_post(&bfs_semaphore);
    // Set Errno to be ebadf
    return -1;
  }
  
  while(bytes_remaining > 0) {
    if(bytes_sent > 0) {
      sem_post(&bfs_semaphore);
      yield();
      sem_wait(&bfs_semaphore);
    }
    
    if(bytes_remaining > MAX_PAYLOAD_SIZE) {
      count = MAX_PAYLOAD_SIZE;
    }
    else {
      count = bytes_remaining;
    }

    cputs("send ");
    if (bfs_send_recv_pkt(bfs_format_pkt(BFS_CWRTE, 
					 fd,
					 0,
					 count,
					 buf+bytes_sent))) {
      cputs("sendf");
      // set eio errno
      sem_post(&bfs_semaphore);
      return -1;
    }
    cputs("sends");

    result = bfs_in_buffer[0] >> 4;

    if(result) {
      break;
    }

    bytes_sent += bfs_in_buffer[4];
    bytes_remaining -= bfs_in_buffer[4];
  }

  sem_post(&bfs_semaphore);

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }
    return -1;    
  }

  return bytes_sent;
}

ssize_t read(int fd, void* buf, size_t count) {
  unsigned char result = 0;
  
  ssize_t bytes_rcvd = 0;
  size_t bytes_remaining = count;

  // Force reads to request at most MAX_PAYLOAD_SIZE bytes
  //  count = (count > MAX_PAYLOAD_SIZE) ? MAX_PAYLOAD_SIZE : count;

  cputs("swait");
  sem_wait(&bfs_semaphore);
  cputs("sgot ");

  if ( (fd >= 256 || fd < 0) || !(fd_table[fd] & O_RDONLY) ) {
    sem_post(&bfs_semaphore);
    // Set Errno to be ebadf
    return -1;
  }

  while(bytes_remaining > 0) {
    if(bytes_rcvd > 0) {
      sem_post(&bfs_semaphore);
      yield();
      sem_wait(&bfs_semaphore);
    }

    if(bytes_remaining > MAX_PAYLOAD_SIZE) {
      count = MAX_PAYLOAD_SIZE;
    }
    else {
      count = bytes_remaining;
    }

    cputs("send ");
    if (bfs_send_recv_pkt(bfs_format_pkt(BFS_CREAD, fd, 0, count, 0))) {
      cputs("sendf");
      // set eio errno
      sem_post(&bfs_semaphore);
      return -1;
    }
    cputs("sends");

    result = bfs_in_buffer[0] >> 4;

    if(result) {
      break;
    }

    memcpy(buf+bytes_rcvd, bfs_in_buffer+4, bfs_in_buffer[3]);

    bytes_rcvd += bfs_in_buffer[3];
    bytes_remaining -= bfs_in_buffer[3];

    if(bfs_in_buffer[3] < count) {
      break;
    }
  }

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }
    sem_post(&bfs_semaphore);

    return -1;    
  }

  sem_post(&bfs_semaphore);

  return bytes_rcvd;
}

off_t lseek(int fd, off_t offset, int whence) {
  unsigned char result = 0;

  if (offset < 0) {
    whence |= BFS_SEEK_BCK;
    offset = -offset;
  }

  sem_wait(&bfs_semaphore);

  if(bfs_send_recv_pkt(bfs_format_pkt(BFS_CSEEK, 
				      fd, 
				      whence, 
				      sizeof(off_t), 
				      (char*) &offset))) {
    cputs("sendf");
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }
  cputs("sends");
  
  result = bfs_in_buffer[0] >> 4;

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }
    sem_post(&bfs_semaphore);

    return (off_t) -1;    
  }

  offset = *((off_t*) bfs_in_buffer + 4);

  sem_post(&bfs_semaphore);
     
  return (off_t) -1;
}

int unlink(const char* pathname) {
  unsigned char result = 0;
  unsigned char length;

  cputs("swait");
  sem_wait(&bfs_semaphore);
  cputs("sgot ");

  length = bfs_format_pkt(BFS_CULNK, 0, 0, strlen(pathname), pathname);

  cputs("send ");  
  if(bfs_send_recv_pkt(length)) {
    cputs("sendf");
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }
  cputs("sends");

  result = bfs_in_buffer[0] >> 4;

  sem_post(&bfs_semaphore);

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }
    return -1;
  }

  return 0;
}

int close(int fd) {
  sem_wait(&bfs_semaphore);
  fd_table[fd] = 0;
  sem_post(&bfs_semaphore);

  return 0;
}

int rename(const char* oldpath, const char* newpath) {
  int fd;
  unsigned char result;

  fd = open(oldpath, O_RDONLY);

  if(fd < 0) {
    return -1;
  }

  sem_wait(&bfs_semaphore);

  if(bfs_send_recv_pkt(bfs_format_pkt(BFS_CRENM, 
				      fd,
				      0,
				      strlen(newpath),
				      newpath))) {
    cputs("sendf");
    // set eio errno
    sem_post(&bfs_semaphore);
    close(fd);
    return -1;
  }

  cputs("sends");
  
  result = bfs_in_buffer[0] >> 4;

  sem_post(&bfs_semaphore);

  close(fd);

  if(result) {
    switch (result) {
    case BFS_EFCKU:  // Huh?
    case BFS_EIO:
      // set eio errno
    case BFS_ENOMEM:
      // set enomem errno
    case BFS_ENOENT:
      // set enoent errno
    case BFS_EISDIR:
      // set eisdir errno
    case BFS_ENOSPC:
      // set enospc errno
    case BFS_ENFILE:
      // set enfile errno
    default:
    }

    return -1;
  }

  return 1;
}
