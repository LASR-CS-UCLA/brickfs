// brickfsd.cpp is the main source file for brickfd, the server
// component for brickfs

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>

#include "brickfsd.h"

#include "liblnp.h"

bfs_file files[255];
unsigned char cur_seq_num = 0;

char fullpath[1024];
char fullpath2[1024];

unsigned char buffer[1024];
unsigned char cbuffer[1024];

// handle SIGINT appropriately
void handle_signal(int signal)
{
  // clean up as appropriate

  exit(0);
}

// send a preformatted packet to the RCX, retrying if necessary.
// non-negative if successful
int send_packet(unsigned char* pbuf, int len) {
  int tries = 0;
  int result = TX_SUCCESS+1;
  printf("Now desperately trying to send a packet\n");
  while ((tries++ < 3) && result) {
    result = lnp_addressing_write(pbuf, len, DEST_ADDR, MY_PORT);
    printf("Trying like mad\n");
    printf("Try number %d\n", tries);
  }
  printf("Out of loop\n");
  /*  if (((pbuf[0]&0xf0)>>4) == BFS_CERR) {
      printf("pbuf is correct\n");
      }
      else {
      printf("pbuf is totally FUCKED\n");
      }
  */
  return result;
}

// send an error response packet.  Non-negative on success.
int send_error(unsigned char errnum, 
	       unsigned char seq_num, 
	       unsigned char fd, 
	       unsigned char flags)
{
  unsigned char pbuf[4];
  int result;
  pbuf[0] = (BFS_CERR << 4) | seq_num;
  printf("pbuf[0] >> 4: %d, pbuf[0] & 0x0f: %d\n",(pbuf[0]&0xf0)>>4,pbuf[0] & 0x0f);
  pbuf[1] = fd;
  pbuf[2] = flags;
  pbuf[3] = errnum;
  result = send_packet(pbuf, 4);

  return result;
}

// send an ok response packet.  Non-negative on success.
int send_ok(unsigned char* data, 
	    int len, 
	    unsigned char seq_num, 
	    unsigned char fd)
{
  unsigned char pbuf[MAX_LEN];
  
  if ((len+4) > MAX_LEN) {
    return 0;
  }

  pbuf[0] = seq_num;
  pbuf[1] = fd;
  pbuf[2] = 0;
  pbuf[3] = (unsigned char)len;

  if (len > 0) {
    memcpy(pbuf+4, data, len);
  }

  return send_packet(pbuf, len+4);
}

// close the specified file descriptor, if currently open
int close_file(int fd) {
  if (files[fd].open) {
    close(files[fd].fd);
  }
  free(files[fd].path);
  files[fd].path = 0;
  files[fd].flags = 0;
  files[fd].open = 0;
  files[fd].file_offset = 0;
  files[fd].whence = SEEK_SET;

  return 0;
}

// open the specified file descriptor, if not currently open
// return a BFSP errno on failure, zero on success.
unsigned char open_file(int fd) {
  int open_flags = 0;
  unsigned int flags = files[fd].flags;

  printf("Flags: %d\n", flags);

  // assemble the correct open flags
  if (flags & BFS_O_READ) {
    if (flags & BFS_O_WRITE) {
      // read/write
      open_flags = O_RDWR;
    } else {
      // read no write
      open_flags = O_RDONLY;
    }
  } else {
    if (flags & BFS_O_WRITE) {
      // write no read
      open_flags = O_WRONLY;
    } else {
      // neither read nor write?
      printf("We're bailing on BFS_EFCKU\n");
      return BFS_EFCKU;
    }
  }
  open_flags |= (flags & BFS_O_CREAT) ? O_CREAT : 0;
  open_flags |= (flags & BFS_O_TRUNC) ? O_TRUNC : 0;
  open_flags |= (flags & BFS_O_APPEND) ? O_APPEND : 0;
  
  // open the file
  strcpy(fullpath, BFS_ROOT);
  strcat(fullpath, files[fd].path);

  printf("Really opening: %s\n", fullpath);

  files[fd].fd = open(fullpath, open_flags, S_IREAD | S_IWRITE);

  if (-1 == files[fd].fd) {
    switch (errno) {
    case ENOENT:
      return BFS_ENOENT;
    case EISDIR:
      return BFS_EISDIR;
    case ENOSPC:
      return BFS_ENOSPC;
    case ENOMEM:
      return BFS_ENOMEM;
    case EMFILE:
    case ENFILE:
      return BFS_ENFILE;
    case EFAULT:
    case ETXTBSY:
    case EROFS:
    case EACCES:
    default:
      return BFS_EIO;
    } 
  }
  files[fd].open = 1;

  printf("Returning OK\n");
  return BFS_EOK;
  
}

// handle a BFS packet, service the request, and send a response
void handle_packet(const unsigned char* data,
		   unsigned char length,
		   unsigned char src)
{
  int pathlength;

  unsigned char command;
  unsigned char seq_num = 0;
  unsigned char fd = 0;
  unsigned char flags;
  unsigned char result;
  int tmp2;
  int tmp;
  off_t offset;
  char* endian_buffer;
  unsigned char bfs_sizeof_off_t;
  unsigned char bytes_remaining;
  int i;

  printf("Handling packet\n");

  if (length < 3) {
    printf("Sending error: BFS_EFCKU\n");
    send_error(BFS_EFCKU, seq_num, fd, 0);
    return;
  }

  command = (data[0] & 0xf0) >> 4;
  seq_num = data[0] & 0x0f;
  printf("command: %d\n",command);
  printf("seq_num: %d\n",seq_num);
  fd = data[1];
  flags = data[2];
  printf("filedes: %d\n",fd);
  printf("flagsss: %d\n",flags);
  
  // check for the correct sequence number
  printf("Checking sequence number\n");
  if (seq_num != cur_seq_num) {
    printf("Sending error: BFS_ESQNC\n");
    send_error(BFS_ESQNC, seq_num, fd, cur_seq_num);
    return;
  }
  printf("Good sequence number\n");
  cur_seq_num = (cur_seq_num+1)%8;

  printf("Processing command %d\n", command);
  switch (command) {
  case BFS_COK: // OK
    // PONG!
    send_ok(0, 0, seq_num, fd);

  case BFS_CERR: // Error
    // why is the client sending this?
    send_error(BFS_EFCKU, seq_num, fd, 0);
    return;

  case BFS_COPEN: // Open
    // 5 is the minimum length for an open packet
    if (length < 5) {
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }

    // close any previously open file on this file descriptor
    close_file(fd);

    // extract the pathname
    pathlength = min(data[3], length-4);
    files[fd].path = (char*)malloc(sizeof(char)*(pathlength+1));
    if (!files[fd].path) {
      printf("Out of Memory\n");
      send_error(BFS_ENOMEM, seq_num, fd, 0);
    }
    memcpy (files[fd].path, data+4, pathlength);
    files[fd].path[pathlength] = '\0';
    files[fd].flags = flags;

    printf("Opening path: %s\n", files[fd].path);

    // TODO: strip off extra .. to avoid going below BFS_ROOT

    // open the file
    result = open_file(fd);
    if (BFS_EOK == result) {
      files[fd].file_offset = 0;
      send_ok(0, 0, seq_num, fd);
    } else {
      printf("I really haven't got a clue\n");
      send_error(result, seq_num, fd, 0);
    }
    return;
    
  case BFS_CREAD: // Read
    printf("\nProcessing read:\n");
    // 4 is the minimum length for a read packet
    if (length < 4) {
      printf("bailing on efcku\n");
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }
    
    // get the number of bytes to read
    tmp = data[3];
    if (tmp > MAX_LEN-4) {
      printf("bailing on efcku for bytes read too many\n");
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }

    if (!files[fd].open) {
      printf("bailing cause the fd isn't open\n");
      send_error(BFS_EBADF, seq_num, fd, 0);
      return;
    }

    printf("actually reading the file\n");
    // service the request
    tmp2 = read(files[fd].fd, buffer, tmp);

    printf("read %d bytes\n", tmp2);
    buffer[tmp2] = '\0';
    printf("read: '%s'\n", buffer);

    if (tmp2 < 0) {
      switch (errno) {
      case EISDIR:
	send_error(BFS_EISDIR, seq_num, fd, 0);
	return;
      case EBADF:
	send_error(BFS_EBADF, seq_num, fd, 0);
	return;
      case EINVAL:
	send_error(BFS_EINVAL, seq_num, fd, 0);
	return;
      case EIO:
      default:
	send_error(BFS_EIO, seq_num, fd, 0);
	return;
      }
    }

    // stuff the data into a character array
    //    for(i = 0; i < tmp; i++) {
    //  cbuffer[i] = (unsigned char) buffer[i];
    //}

    files[fd].file_offset += tmp2;

    printf("sending crap to the brick\n");
    send_ok((unsigned char*) buffer, tmp2, seq_num, fd);
    return;

  case BFS_CWRTE: // Write
    printf("Beginning write\n");
    // 4 is the minimum length for a write packet
    if (length < 4) {
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }

    // get the length of the data
    tmp = min(data[3], MAX_LEN-4);

    if (!files[fd].open) {
      printf("Sending EBADF\n");
      send_error(BFS_EBADF, seq_num, fd, 0);
      return;
    }

    printf("Trying to write %d bytes.\n", tmp);
    // service the request
    tmp2 = write(files[fd].fd, data+4, tmp);
    printf("Wrote %d bytes.\n", tmp2);

    if (tmp2 < 0) {
      switch (errno) {
      case ENOSPC:
	send_error(BFS_ENOSPC, seq_num, fd, 0);
	return;
      case EBADF:
	send_error(BFS_EBADF, seq_num, fd, 0);
	return;
      case EINVAL:
	send_error(BFS_EINVAL, seq_num, fd, 0);
	return;
      case EIO:
      default:
	send_error(BFS_EIO, seq_num, fd, 0);
	return;
      }
    }

    files[fd].file_offset += tmp2;

    cbuffer[0] = (unsigned char) tmp2;
    send_ok(cbuffer, 1, seq_num, fd);
    return;

  case BFS_CSEEK: // Seek
    printf("Attempting seek.\n");

    // 4 is the minimum length for a seek packet
    if (length < 4) {
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }
    
    // see if the file is open
    if (!files[fd].open) {
      send_error(BFS_EBADF, seq_num, fd, 0);
      return;
    }

    // get offset value
    offset = 0;
    endian_buffer = (char*) &offset;
    i = 0;
    bfs_sizeof_off_t = data[3];
    bytes_remaining = data[3];

    while(bytes_remaining > 0) {
      endian_buffer[i++] = data[ 3 + bytes_remaining ];
      --bytes_remaining;
    }

    printf("Computed offset of: %d\n", (int) offset);

    // enforce mutual exclusivity of the whence flags
    if (((flags & BFS_SEEK_SET) && (flags & BFS_SEEK_CUR)) ||
	((flags & BFS_SEEK_SET) && (flags & BFS_SEEK_END)) ||
	((flags & BFS_SEEK_CUR) && (flags & BFS_SEEK_END))) {
      send_error(BFS_EINVAL, seq_num, fd, 0);
      return;
    }

    if (flags & BFS_SEEK_BCK) offset = -offset;

    if (flags & BFS_SEEK_SET) {
      files[fd].whence = SEEK_SET;
      files[fd].file_offset = offset;
    }
    if (flags & BFS_SEEK_CUR) {
      files[fd].file_offset += offset;
    }
    if (flags & BFS_SEEK_END) {
      files[fd].whence = SEEK_END;
      files[fd].file_offset = offset;
    }

    if ((off_t)-1 == (offset = lseek(files[fd].fd,
				     files[fd].file_offset,
				     files[fd].whence))) {
      send_error(BFS_EINVAL, seq_num, fd, 0);
    }
    
    endian_buffer = (char*) &offset;
    bytes_remaining = data[3];
    i = 0;

    while(bytes_remaining > 0) {
      buffer[bytes_remaining] = endian_buffer[i++];
      --bytes_remaining;
    }

    send_ok(buffer, bfs_sizeof_off_t, seq_num, fd);
    return;

  case BFS_CULNK: // Unlink
    printf("Trying to unlink\n");

    if (length < 5 && data[3] > 0 && (data[3] + 4) <= length) {
      printf("Bailing on efcku\n");
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }

    memcpy(buffer, data+4, data[3]);
    buffer[data[3]] = 0;

    strcpy(fullpath, BFS_ROOT);
    strcat(fullpath, (char*) buffer);

    printf("Trying to unlink: %s\n", buffer);
    printf("Full path is: %s\n", fullpath);

    if(unlink(fullpath)) {
      switch(errno) {
      case EISDIR:
	send_error(BFS_EISDIR, seq_num, fd, 0);
	break;
      case ENOENT: 
	send_error(BFS_ENOENT, seq_num, fd, 0);
	break;
      case ENOMEM:
	send_error(BFS_ENOMEM, seq_num, fd, 0);
	break;
      default:
	send_error(BFS_EIO, seq_num, fd, 0);
      }

      printf("The price is wrong, bitch!\n");
      return;
    }

    printf("Unlink suscusflkdlke\n");
    
    send_ok(0, 0, seq_num, fd);

    return;

  case BFS_CMKDR: // Mkdir
    // 5 is the minimum length for a mkdir packet
    if (length < 5) {
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }

    send_error(BFS_ENOSYS, seq_num, fd, 0);
    return;

  case BFS_CRENM: // Rename
    // 5 is the minimum length for a rename packet
    if (length < 5) {
      send_error(BFS_EFCKU, seq_num, fd, 0);
      return;
    }
    
    // open the file
    strcpy(fullpath, BFS_ROOT);
    strcat(fullpath, files[fd].path);

    pathlength = min(data[3], length-4);
    free(files[fd].path);
    files[fd].path = (char*)malloc(sizeof(char)*(pathlength+1));
    if (!files[fd].path) {
      send_error(BFS_ENOMEM, seq_num, fd, 0);
    }
    memcpy (files[fd].path, data+4, pathlength);
    files[fd].path[pathlength] = '\0';

    strcpy(fullpath2, BFS_ROOT);
    strcat(fullpath2, files[fd].path);

    tmp2 = rename(fullpath, fullpath2);
    
    if (tmp2 < 0) {
      switch (errno) {
      case EINVAL:
	send_error(BFS_EINVAL, seq_num, fd, 0);
	return;
      case ENOMEM:
	send_error(BFS_ENOMEM, seq_num, fd, 0);
	return;
      case ENOSPC:
	send_error(BFS_ENOSPC, seq_num, fd, 0);
	return;
      case EISDIR:
	send_error(BFS_EISDIR, seq_num, fd, 0);
	return;
      case EIO:
      default:
	send_error(BFS_EIO, seq_num, fd, 0);
	return;

      }
    }

    send_ok(0, 0, seq_num, fd);
    return;

  default: // unknown
    send_error(BFS_ENOSYS, seq_num, fd, 0);

  }
}

int main(int argc, char *argv[])
{
  umask(077);

  // initialize the open files section
  bzero(files, sizeof(bfs_file)*255);

  // initialize LNP
  if ( lnp_init(0,0,0,0,0) ) {
    perror("FATAL: Failed to initialize LNP");
    exit(1);
  }
  printf("LNP Initialized\n");

  // set event handlers
  lnp_addressing_set_handler (MY_PORT, handle_packet);
  signal(SIGINT, handle_signal);
  
  // wait for events
  while (1) {
    sleep(0xffffffff);
  }
  return 0;
}

