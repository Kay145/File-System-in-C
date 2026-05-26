#include "disk.h"
#include "fs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// In memory runtime caches of our file system structures
static Superblock runtime_sb;
static Inode runtime_inodes[MAX_FILES];
static int is_mounted = 0;

// Format the raw disk with a clean, brand-new file system structure
int fs_format() {
    
    printf("Formatting virtual disk...\n");

    // 1. Sort up the global Superblock settings
    Superblock sb;
    sb.magic = FS_MAGIC;
    sb.num_blocks = NUM_BLOCKS; // 128 blocks from disk.h
    sb.num_inodes = MAX_FILES;  // 16 files from fs.h
    sb.inode_table_block = 1;   // Inode table starts right after Superblock
    sb.data_start_block = 3;    // Data blocks start after 2 blocks of Inodes

    // Create a temporary 512 bytes boock buffer to write structures safely
    char block_buffer[BLOCK_SIZE];

    // Clear buffer and copy our superblock structure into it
    memset(block_buffer, 0, BLOCK_SIZE);
    memcpy(block_buffer, &sb, sizeof(Superblock));

    // Write the superblock to Block 0
    if (disk_write(0, block_buffer) != 0) {
        fprintf(stderr, "Format Error: Failed to write Superblock to Block -.\n");
        return -1;
    }

    // 2. Create a completely emptym wiped inode table
    memset(block_buffer, 0, BLOCK_SIZE);

    // Write empty blocks across our Inode table regoin
    if (disk_write(1, block_buffer) != 0 || disk_write(2, block_buffer) != 0) {
        fprintf(stderr, "Format Error: Failed to clear Inode table blocks.\n");
        return -1;
    }

    printf("Disk formatted successfully with MyFS!\n");
    return 0;
}

// Mount the file system from the virtual disk into system memory
int fs_mount() {

    char block_buffer[BLOCK_SIZE];

    // 1. Read Block 0 to extract the Superblock
    if (disk_read(0, block_buffer) != 0) {
        fprintf(stderr, "Mount Error: Could not read Block 0.\n");
        return -1;
    }

    memcpy(&runtime_sb, block_buffer, sizeof(Superblock));
    
    // 2. Validate the Magic number to ensure it's our file system type
    if (runtime_sb.magic != FS_MAGIC) {
        fprintf(stderr, "Mount Error: Invalid magic number (0x%X). Disk is unformatted.\n", runtime_sb.magic);
        return -1;
    }

    // 3. Read the Inode table blocks into our active runtime memory cache
    // Block 1 holds Inodes 0-7 Block 2 holds Inodes 8-15
    if (disk_read(1, block_buffer) != 0) return -1;
    memcpy(&runtime_inodes[0], block_buffer, BLOCK_SIZE);

    if (disk_read(2, block_buffer) != 0) return -1;
    memcpy(&runtime_inodes[8], block_buffer, BLOCK_SIZE);

    is_mounted = 1;
    printf("File system mounted successfully!\n");
    return 0;
}

// A helper function to print the current internal status of the file system
void fs_debug() {

    printf("\n==== FILE SYSTEM DIAGNOSTICS ====\n");
    printf("Mounted Status:     %s\n", is_mounted ? "YES" : "NO");

    if (!is_mounted) return;

    printf("Magic Number: 0x%X\n", runtime_sb.magic);
    printf("Total Disk Size: %d blocks (%d KB)\n", runtime_sb.num_blocks, (runtime_sb.num_blocks * BLOCK_SIZE) / 1024);
    printf("Inode Table Pos: Block %d\n", runtime_sb.inode_table_block);
    printf("Data Blocks Pos: Block %d\n", runtime_sb.data_start_block);
    printf("========================================\n\n");

}

// Internal Helper:  Scans all the inodes to find the first totally free data block index
static int find_free_block() {
    int occupied_blocks[NUM_BLOCKS] = {0};

    // Mark blocks used by the system architecture (Blocks 0, 1, 2)
    occupied_blocks[0] = 1;
    occupied_blocks[1] = 1;
    occupied_blocks[2] = 1;

    // Scan through all active inodes and mark their assigned blocks as occupied
    for (int i = 0; i < MAX_FILES; i++) {
        if (runtime_inodes[i].is_used) {
            for (int j = 0; j < BLOCK_PER_FILE; j++) {
                int block_num = runtime_inodes[i].direct_blocks[j];
                if (block_num > 0) {
                    occupied_blocks[block_num] = 1;
                }
            } 
        }
    }

    // Return the first block index that is still marked 0 (false)
    for (int i = runtime_sb.data_start_block; i < NUM_BLOCKS; i++) {
        if (occupied_blocks[i] == 0) {
            return i;
        }
    }
    return -1; // Disk is completely full  
}

// Create an empty file metadata entry
int fs_create(const char *name) {
    if (!is_mounted) return -1;

    // 1. Check if file already exists
    for (int i = 0; i < MAX_FILES; i++) {
        if (!runtime_inodes[i].is_used) {
            runtime_inodes[i].is_used = 1;
            strncpy(runtime_inodes[i].filename, name, MAX_FILENAME);
            runtime_inodes[i].size = 0;

            // Clear out block pointers (-1 means unassigned)
            for (int j = 0; j < BLOCK_PER_FILE; j++) {
                runtime_inodes[i].direct_blocks[j] = -1;
            }

            printf("File '%s created successfully at Inode %d.\n", name, i);
            return 0;
        }
    }

    fprintf(stderr, "Create Error: No free inodes left (Max %d files).\n", MAX_FILES);
    return -1;
}

// Write data to a file (Multiple blocks write for this step)
int fs_write(const char *name, const char *data) {
    if (!is_mounted) return -1;

    int inode_idx = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (runtime_inodes[i].is_used && strcmp(runtime_inodes[i].filename, name) == 0) {
            inode_idx = i;
            break;
        }
    }

    if (inode_idx == -1) {
        fprintf(stderr, "Write Error: File '%s' not found.\n", name);
        return -1;
    }

    int data_len = strlen(data);
    int blocks_needed = (data_len + BLOCK_SIZE - 1) / BLOCK_SIZE; 

    if (blocks_needed > BLOCK_PER_FILE) {
        fprintf(stderr, "Write Error: Data exceeds max file limit.\n");
        return -1;
    }

    printf("Writing '%s' (%d bytes) -> requires %d block(s).\n", name, data_len, blocks_needed);

    const char *data_ptr = data;

    for (int b = 0; b < blocks_needed; b++) {
        int free_block = find_free_block();
        if (free_block == -1) {
            fprintf(stderr, "Write Error: Disk is full.\n");
            return -1;
        }

        // Direct write from our string pointer to the disk!
        // No temporary stack buffers to smash.
        if (disk_write(free_block, data_ptr) != 0) {
            return -1;
        }

        runtime_inodes[inode_idx].direct_blocks[b] = free_block;
        data_ptr += BLOCK_SIZE; // Move to the next 512-byte chunk group
    }

    runtime_inodes[inode_idx].size = data_len;

    // Direct write of Inodes without stack arrays
    disk_write(1, (char*)&runtime_inodes[0]);
    disk_write(2, (char*)&runtime_inodes[8]);

    printf("Successfully wrote '%s' across %d blocks.\n", name, blocks_needed);
    return 0;
}

// Display a clean structural listing of all files present on our system
void fs_list() {
    printf("\n--- SYSTEM FILE DIRECTORY---\n");
    int empty = 1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (runtime_inodes[i].is_used) {
            printf("Inode: %d | Name: %-15s | Size: %3d bytes | Allocated Block: %d\n", i, runtime_inodes[i].filename, runtime_inodes[i].size, runtime_inodes[i].direct_blocks[0]);
            empty = 0;
        }
    }
    if (empty) printf("(No files found on drive)\n");
    printf("-------------------------------------\n");
}


// Reads data out of an existing file into a user-provided buffer
int fs_read(const char *name, char *output_buffer) {
    if (!is_mounted) return -1;

    int inode_idx = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (runtime_inodes[i].is_used && strcmp(runtime_inodes[i].filename, name) == 0) {
            inode_idx = i;
            break;
        }
    }

    if (inode_idx == -1) {
        fprintf(stderr, "Read Error: File '%s' not found.\n", name);
        return -1;
    }

    int file_size = runtime_inodes[inode_idx].size;
    if (file_size == 0) {
        output_buffer[0] = '\0';
        return 0;
    }

    char *output_ptr = output_buffer;

    for (int b = 0; b < BLOCK_PER_FILE; b++) {
        int target_block = runtime_inodes[inode_idx].direct_blocks[b];
        if (target_block == -1) break;

        // Have disk_read dump bytes DIRECTLY into our output string location!
        if (disk_read(target_block, output_ptr) != 0) {
            return -1;
        }

        output_ptr += BLOCK_SIZE; // Advance destination pointer by a block width
    }

    // Put the safe null-terminator exactly at the end of the real file size
    output_buffer[file_size] = '\0';
    return file_size;
}

int fs_delete(const char *name) {
    if (!is_mounted) return -1;

    // 1. Locate the target file's Inode
    int inode_idx = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if(runtime_inodes[i].is_used && strcmp(runtime_inodes[i].filename, name) == 0) {
            inode_idx = i;
            break;
        }
    }

    if (inode_idx == -1) {
        fprintf(stderr, "Delete Error: File '%s' not found.\n", name);
        return -1;
    }

    printf("Deleting file '%s' from system...\n", name);

    // 2. Release all allocated data blocks back to the free pool
    for (int b = 0; b < BLOCK_PER_FILE; b++) {
        runtime_inodes[inode_idx].direct_blocks[b] = -1;
    }

    // 3. Reset the Inode metadata properties
    runtime_inodes[inode_idx].size = 0;
    runtime_inodes[inode_idx].is_used = 0;
    memset(runtime_inodes[inode_idx].filename, 0, MAX_FILENAME + 1);

    // 4. Commit the changes back to the physical disk file
    disk_write(1, (char *)&runtime_inodes[0]);
    disk_write(2, (char *)&runtime_inodes[8]);

    printf("File '%s' successfully deleted.\n", name);
    return 0;
}