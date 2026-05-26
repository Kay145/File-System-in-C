#ifndef DISK_H
#define DISK_H

#define BLOCK_SIZE 512 // Size of individial blocks in bytes
#define NUM_BLOCKS 128  // Total number of blocks (64KB)

// Stimulates powering on/mounting the physical disk file
int disk_init(const char *filemame);

// Closes the connection to the physical disk file
void (disk_close());

// Reads exactly ONE block (512 bytes) form the disk into a memory buffer
int disk_read(int block_num, char *buffer);

// Writes exactly One Block from a memory buffer onto the disk
int disk_write(int block_num, const char *buffer);

#endif