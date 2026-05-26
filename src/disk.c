#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk.h"

static FILE *disk_file = NULL;

int disk_init(const char *filename) {

    // Try to open the existing file for reading and writing
    disk_file = fopen(filename, "rb+");

    // If it doesn't exist, create a brand new empty disk file
    if (disk_file == NULL) {
        disk_file = fopen(filename, "wb+");
        if (disk_file == NULL) {
            perror("Error creating virtual disk file");
            return -1;
        }
        
        // Allocate empty space for our disk (fill it with 0s)
        char empty_block[BLOCK_SIZE] = {0};
        for (int i = 0; i < NUM_BLOCKS; ++i) {
            fwrite(empty_block, 1, BLOCK_SIZE, disk_file);
        }
        printf("Created a brand new virtual disk: %s (%d KB)\n", filename, (NUM_BLOCKS * BLOCK_SIZE) / 1024);
    } else  {
        fseek(disk_file, 0, SEEK_SET);
        printf("Opened existing virtual disk: %s\n", filename);
    }

    return 0;
}

int disk_read(int block_num, char *buffer) {
    if (disk_file == NULL || block_num < 0 || block_num >= NUM_BLOCKS) {
        fprintf(stderr, "Disk Error: Invalid block read request (%d)\n", block_num);
        return -1;
    }

    // Move file pointer to the start of the requested block
    fseek(disk_file, block_num * BLOCK_SIZE, SEEK_SET);

    // Read exactly 512 bytes into the buffer
    size_t bytes_read = fread(buffer, 1, BLOCK_SIZE, disk_file);
    return (bytes_read == BLOCK_SIZE) ? 0 : -1;
}

int disk_write(int block_num, const char *buffer) {
    if (disk_file == NULL || block_num < 0 || block_num >= NUM_BLOCKS) {
        fprintf(stderr, "Disk Error: Invalid block read request (%d)\n", block_num);
        return -1;
    }

    // Move file pointer to the start of the requested block
    fseek(disk_file, block_num * BLOCK_SIZE, SEEK_SET);

    // Write exactly 512 bytes from the buffer to the disk file
    size_t bytes_written = fwrite(buffer, 1, BLOCK_SIZE, disk_file);

    // Force the OS to physically write data to the medium right now
    fflush(disk_file);

    return (bytes_written == BLOCK_SIZE) ? 0 : -1; 
}

void disk_close() {
    if (disk_file != NULL) {
        fclose(disk_file);
        disk_file = NULL;
        printf("Virtual disk closed cleanly.\n");
    }
}