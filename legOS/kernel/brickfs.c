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
#define BFS_EBADP   10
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

const char* CLEAR = "     ";
const char* WAIT = "wait ";

// wake up call back for wait_event
// returns true when the calling process should wake up
wakeup_t bfs_sleep(wakeup_t timeout) {
  return bfs_wake;
}

// network interrupt handler for bfs packets
void bfs_handler(const unsigned char* data, 
		 unsigned char length, 
		 unsigned char src) {

  // check to make sure the source is the expected endpoint
  //  if(src == DEST_ADDR) {
  memcpy(bfs_in_buffer, data, length);
  bfs_wake = 1;
  //  }

}

// initialization function
// to be called by the operating system at boot time
void bfs_init() {

  sem_init(&bfs_semaphore, 0, 1);

  // zero the file descriptor table
  memset(fd_table, 0, MAX_OPEN_FILES);

  // register the bfs interrupt handler
  lnp_addressing_set_handler(BFS_PORT, &bfs_handler);
  bfs_seq_num = 0;
}

// send a packet and wait for the response from the tower
// bfs_send_recv_pkt also handler sequence number auto-negotiate
int bfs_send_recv_pkt(unsigned char length) {
  int i;
  int result = 1;
  int loop = 1;

  // while successful transaction has not completed
  while(loop) {
    bfs_wake = 0;
    result = 1;

    // repeatedly try sending the packet until success or MAX_TX_RETRIES
    for(i=0; i < MAX_TX_RETRIES && result; ++i) {
      if(i>0) {
	sleep(1);
      }
      result = lnp_addressing_write(bfs_out_buffer, length, DEST_ADDR, 
				    BFS_PORT);
    }
    
    // in the event of lnp error, return error value
    if(result) {
      return result;
    }

    // wait for the respose from the tower
    cputs(WAIT);
    wait_event(&bfs_sleep, 0);
    cputs(CLEAR);
    
    // check sequence number and auto-negotiate if necessary
    if (((bfs_in_buffer[0] & 0xf0)>>4) == BFS_CERR) {
      if (bfs_in_buffer[3] == BFS_ESQNC) {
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

  // transaction successful
  return 0;
}

// bfs_format_pkt takes command, file descriptor, flags, payload length,
// and a pointer to a payload. it copies all of these into the appropriate
// places in the bfs_out_buffer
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

// allocate a file descriptor, provided there is one available
int bfs_allocate_fd(unsigned char* fd) {
  int i;

  for(i = 0; i < MAX_OPEN_FILES; i++)
    if (fd_table[i] == 0) {
      *fd = i;
      return 0;
    }

  return 1;
}

// POSIX-compliant open()
int open(const char* pathname, int flags) {

  unsigned char fd;
  unsigned char result = 0;
  unsigned char length;

  cputs(WAIT);
  sem_wait(&bfs_semaphore);
  cputs(CLEAR);

  if(bfs_allocate_fd(&fd)) {
    sleep(2);
    // set max_files errno
    sem_post(&bfs_semaphore);
    return -1;
  }

  length = bfs_format_pkt(BFS_COPEN, fd, flags, strlen(pathname), pathname);

  if(bfs_send_recv_pkt(length)) {
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }

  result = bfs_in_buffer[0] >> 4;

  if(!result) {
    fd_table[fd] = (unsigned char)(flags);
  }

  sem_post(&bfs_semaphore);

  if(result) {
    switch (result) {
    case BFS_EBADP:  // Huh?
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

// POSIX-compliant write()
ssize_t write(int fd, const void* buf, size_t count) {
  unsigned char result = 0;
  ssize_t bytes_sent = 0;
  size_t bytes_remaining = count;

  cputs(WAIT);
  sem_wait(&bfs_semaphore);
  cputs(CLEAR);

  if ( (fd >= 256 || fd < 0) || !(fd_table[fd] & O_WRONLY) ) {
    sem_post(&bfs_semaphore);
    // Set Errno to be ebadf
    return -1;
  }
  
  // split up the write over multiple packets if necessary
  while(bytes_remaining > 0) {
    // if we're using multiple packets, yield between packets
    // to give others a chance to use bfs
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

    if (bfs_send_recv_pkt(bfs_format_pkt(BFS_CWRTE, 
					 fd,
					 0,
					 count,
					 buf+bytes_sent))) {
      // set eio errno
      sem_post(&bfs_semaphore);
      return -1;
    }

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
    case BFS_EBADP:  // Huh?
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

// POSIX-compliant read()
ssize_t read(int fd, void* buf, size_t count) {
  unsigned char result = 0;
  
  ssize_t bytes_rcvd = 0;
  size_t bytes_remaining = count;

  cputs(WAIT);
  sem_wait(&bfs_semaphore);
  cputs(CLEAR);

  // make sure the file descriptor is good
  if ( (fd >= 256 || fd < 0) || !(fd_table[fd] & O_RDONLY) ) {
    sem_post(&bfs_semaphore);
    // Set Errno to be ebadf
    return -1;
  }

  // split up reads across multiple packets, if necessary
  while(bytes_remaining > 0) {
    if(bytes_rcvd > 0) {
      // if we're using multiple packets, yield between packets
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

    if (bfs_send_recv_pkt(bfs_format_pkt(BFS_CREAD, fd, 0, count, 0))) {
      // set eio errno
      sem_post(&bfs_semaphore);
      return -1;
    }

    result = bfs_in_buffer[0] >> 4;

    if(result) {
      break;
    }

    // copy the payload into the buffer provided by the caller
    memcpy(buf+bytes_rcvd, bfs_in_buffer+4, bfs_in_buffer[3]);

    bytes_rcvd += bfs_in_buffer[3];
    bytes_remaining -= bfs_in_buffer[3];

    if(bfs_in_buffer[3] < count) {
      break;
    }
  }

  if(result) {
    switch (result) {
    case BFS_EBADP:  // Huh?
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

// POSIX-compliant lseek()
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
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }
  
  result = bfs_in_buffer[0] >> 4;

  if(result) {
    switch (result) {
    case BFS_EBADP:  // Huh?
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
     
  return offset;
}

// POSIX-compliant unlink()
// Caution: on systems other than Linux, POSIX unlink can unlink directories
// possibly resulting in damage to the filesystem.  
int unlink(const char* pathname) {
  unsigned char result = 0;
  unsigned char length;

  cputs(WAIT);
  sem_wait(&bfs_semaphore);
  cputs(CLEAR);

  length = bfs_format_pkt(BFS_CULNK, 0, 0, strlen(pathname), pathname);

  if(bfs_send_recv_pkt(length)) {
    // set eio errno
    sem_post(&bfs_semaphore);
    return -1;
  }

  result = bfs_in_buffer[0] >> 4;

  sem_post(&bfs_semaphore);

  if(result) {
    switch (result) {
    case BFS_EBADP:  // Huh?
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


// POSIX-compliant close
// close only releases the file descriptor on the client side;
// the actual file on the server is not closed until shutdown
// or file descriptor reuse
int close(int fd) {
  sem_wait(&bfs_semaphore);
  fd_table[fd] = 0;
  sem_post(&bfs_semaphore);

  return 0;
}

// POSIX-compliant rename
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
    // set eio errno
    sem_post(&bfs_semaphore);
    close(fd);
    return -1;
  }

  result = bfs_in_buffer[0] >> 4;

  sem_post(&bfs_semaphore);

  close(fd);

  if(result) {
    switch (result) {
    case BFS_EBADP:  // Huh?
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
