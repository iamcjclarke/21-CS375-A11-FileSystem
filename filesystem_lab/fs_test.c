// fs_test.c
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_NAME 256
#define BUFFER_SIZE 4096

struct inode {
    int id;
    int size;
    char permissions[10];
    int ref_count;
    int blocks[12];
    int owner_uid;
    long timestamp;
};

struct dir_entry {
    char name[MAX_NAME];
    int inode_id;
    int is_soft_link;
    char link_path[MAX_NAME];
};

struct log_entry {
    char operation[MAX_NAME];
    long timestamp;
    unsigned int hash;
};

struct simplefs {
    char blocks[1024][4096];
    struct inode inodes[128];
    struct dir_entry directory[128];
    struct log_entry logs[100];
    int block_count;
    int inode_count;
    int dir_count;
    int log_count;
};

extern void init_fs(struct simplefs *fs);
extern int create_file(struct simplefs *fs, const char *name, const char *permissions, int uid, const char *data);
extern int read_file(struct simplefs *fs, const char *name, int uid, char *buffer, int max_len);
extern int create_hard_link(struct simplefs *fs, const char *existing_name, const char *new_name, int uid);
extern int create_soft_link(struct simplefs *fs, const char *existing_name, const char *new_name, int uid);
extern void print_logs(struct simplefs *fs);

int main() {
    struct simplefs fs;
    init_fs(&fs);

    char buffer[BUFFER_SIZE];

    printf("Creating file1.txt...\n");
    create_file(&fs, "file1.txt", "rw-r--r--", 1001, "Hello, Filesystem!");

    printf("\nReading file as owner UID 1001...\n");
    if (read_file(&fs, "file1.txt", 1001, buffer, BUFFER_SIZE) > 0) {
        printf("Read: %s\n", buffer);
    } else {
        printf("Read failed\n");
    }

    printf("\nTesting unauthorized access as UID 1002...\n");
    if (read_file(&fs, "file1.txt", 1002, buffer, BUFFER_SIZE) > 0) {
        printf("Unauthorized read worked: %s\n", buffer);
    } else {
        printf("Permission denied for UID 1002\n");
    }

    printf("\nCreating hard link...\n");
    create_hard_link(&fs, "file1.txt", "file1_link.txt", 1001);

    if (read_file(&fs, "file1_link.txt", 1001, buffer, BUFFER_SIZE) > 0) {
        printf("Hard link read: %s\n", buffer);
    } else {
        printf("Hard link read failed\n");
    }

    printf("\nCreating soft link...\n");
    create_soft_link(&fs, "file1.txt", "file1_soft.txt", 1001);

    if (read_file(&fs, "file1_soft.txt", 1001, buffer, BUFFER_SIZE) > 0) {
        printf("Soft link read: %s\n", buffer);
    } else {
        printf("Soft link read failed\n");
    }

    print_logs(&fs);

    return 0;
}
