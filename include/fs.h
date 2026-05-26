#ifndef FS_H
#define FS_H

#include "disk.h"


#define FS_MAGIC 0x463594D // "MYSF" in hex 
#define MAX_FILENAME 31 // Max chars for a filename
#define MAX_FILES 16    // Max number of files our FS can hold
#define BLOCK_PER_FILE 8 // Max data blocks a single file can look at

// 1. The inode Structure (Metadata for a single file)
typedef struct {
    char filename[MAX_FILENAME + 1]; // +1 for null terminators
    int size; // Current size of the file in bytes
    int is_used; // 0 = deleted/free, 1 = active file
    int direct_blocks[BLOCK_PER_FILE]; // Array of block numbers where data lives

}Inode;

// 2. The Superblock Structure (Global metadata)
typedef struct {
    int magic;                  // Magic number to validate file system
    int num_blocks;             // Total blocks on the virtual disk
    int num_inodes;             // Total inodes available
    int inode_table_block;      // Which block number the Inode Table starts at
    int data_start_block;       // Which block number the raw data blocks start at
}Superblock;

// 3. File System API Functions 
int fs_format();
int fs_mount();
void fs_debug();

// 4. File Creation and Data Writing API
int fs_create(const char *name);
int fs_write(const char *name, const char *data);
void fs_list();

// Reading data from a file
int fs_read(const char *name, char *output_buffer);

int fs_delete(const char *name);

#endif