/*! \file   brickfs.c
    \brief  Implementation of BrickFS
    \author Admarkder
*/

#define MPMTNST

#define MAX_OPEN_FILES 256
#define MAX_PKT_SIZE 251

#defile BFS_PORT  8
#defile DEST_HOST 0
#defile DEST_PORT 8
#defile DEST_ADDR ( (DEST_HOST << 4) | DEST_PORT )

#include <fcntl.h>
#include <lnp.h>
#include <semaphore.h>

sem_t bfs_semaphore;

int bfs_sleep = 0;

unsigned char fd_table[MAX_OPEN_FILES];
unsigned char bfs_in_buffer[MAX_PKT_SIZE];
unsigned char bfs_out_buffer[MAX_PKT_SIZE];


wakeup_t bfs_wake(wakeup_t timeout) {
  return !bfs_sleep;
}

void bfs_handler(const unsigned char* data, 
		 unsigned char length, 
		 unsigned char src) {

  // check to make sure the source is the expected endpoint
  if(src == DEST_ADDR) {
    memcpy(data, bfs_in_buffer, length);
    bfs_sleep = 0;
  }

}

void bfs_init() {

  sem_init(&bfs_semaphore, 0, 1);

  // zero the file descriptor table
  memset(fd_table, 0, MAX_OPEN_FILES);

  lnp_addressing_set_handler(BFS_PORT, bfs_handler);
}

int bfs_send_recv_pkt(unsigned char length) {
  int i;
  int result = 1;

  for(i=0; i < MAX_TX_RETRIES && result; ++i) {
    result = lnp_addressing_write(bfs_out_buffer, length, DEST_ADDR, BFS_PORT);
    sleep(1);
  }
  
  if(result) {
    return result;
  }
    
  bfs_sleep = 1;
  wait_event(&bfs_wake, 0);
}

unsigned char bfs_format_pkt(unsigned char command, 
			     unsigned char fd,
			     unsigned char flags,
			     unsigned char length,
			     unsigned char* payload) {

  bfs_out_buffer[0] = ( command << 4 ) | seq_num;
  bfs_out_buffer[1] = fd;
  bfs_out_buffer[2] = flags;
  bfs_out_buffer[3] = length;

  if(length) {
    memcpy(bfs_out_buffer+4, payload, length);
  }
  
  return (length + (length ? 4 : 3));
}


int open(const char* pathname, int flags) {
  sem_wait(&bfs_semaphore);
  
  unsigned char command;
  unsigned char fd = 0;
  unsigned char flags;
  unsigned char result;

  
    
  sem_post(&bfs_semaphore);
  }
