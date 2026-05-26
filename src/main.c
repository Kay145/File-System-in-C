#include <stdio.h>
#include "disk.h"
#include "fs.h"

int main() {
    
    // 1. Boot up and format a fresh playground
    if (disk_init("virtual_disk.bin") != 0) return -1;
    fs_format();
    if (fs_mount() != 0) {disk_close(); return -1; }

    // 2. Create file 1
    fs_create("delete_me.txt");
    fs_write("delete_me.txt", "This data will be wiped out shortly.");
    
    // 3. Create file 2 
    fs_create("keep_me.json");
    fs_write("keep_me.json", "{ \"status\": \"secure\" }");

    // . Print current state
    printf("\n---- Directory Before Deletion ----");
    fs_list();

    // 4. Delete file 1
    fs_delete("delete_me.txt");

    // 5. Create a new file to verify that the system reuese block 3
    printf("Testing space recycling...\n");
    fs_create("new_file.txt");
    fs_write("new_file.txt", "Recycled space!");

    fs_list();

    disk_close();
    return 0;
}