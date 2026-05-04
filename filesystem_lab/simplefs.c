#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BLOCK_SIZE 4096
#define MAX_BLOCKS 1024
#define MAX_INODES 128
#define MAX_NAME 256
#define MAX_LOGS 100

// Inode structure
struct inode {
    int id;
    int size;
    char permissions[10];   // e.g., "rwxr-xr-x"
    int ref_count;          // For hard links
    int blocks[12];         // Direct block pointers
    int owner_uid;
    time_t timestamp;
};

// Directory entry
struct dir_entry {
    char name[MAX_NAME];
    int inode_id;
    int is_soft_link;       // 1 for soft link, 0 for hard link/file
    char link_path[MAX_NAME];
};

// Log entry
struct log_entry {
    char operation[MAX_NAME];
    time_t timestamp;
    unsigned int hash;      // Simple hash for integrity
};

// Filesystem structure
struct simplefs {
    char blocks[MAX_BLOCKS][BLOCK_SIZE];
    struct inode inodes[MAX_INODES];
    struct dir_entry directory[MAX_INODES];
    struct log_entry logs[MAX_LOGS];
    int block_count;
    int inode_count;
    int dir_count;
    int log_count;
};

void init_fs(struct simplefs *fs) {
    memset(fs, 0, sizeof(struct simplefs));
    fs->block_count = 0;
    fs->inode_count = 0;
    fs->dir_count = 0;
    fs->log_count = 0;
}

int create_file(struct simplefs *fs, const char *name, const char *permissions, int uid, const char *data) {
    if (fs->inode_count >= MAX_INODES || fs->block_count >= MAX_BLOCKS) return -1;

    struct inode *inode = &fs->inodes[fs->inode_count];
    inode->id = fs->inode_count++;
    inode->size = strlen(data);
    strncpy(inode->permissions, permissions, 10);
    inode->ref_count = 1;
    inode->owner_uid = uid;
    inode->timestamp = time(NULL);

    // Allocate block
    int block_id = fs->block_count++;
    inode->blocks[0] = block_id;

    // Simulate encryption with XOR
    for (int i = 0; i < inode->size && i < BLOCK_SIZE; i++) {
        fs->blocks[block_id][i] = data[i] ^ 0x55;
    }

    // Add to directory
    struct dir_entry *entry = &fs->directory[fs->dir_count++];
    strncpy(entry->name, name, MAX_NAME);
    entry->inode_id = inode->id;
    entry->is_soft_link = 0;

    // Log operation
    struct log_entry *log = &fs->logs[fs->log_count % MAX_LOGS];
    snprintf(log->operation, MAX_NAME, "Created file %s by UID %d", name, uid);
    log->timestamp = time(NULL);
    log->hash = inode->id ^ (int)log->timestamp;
    fs->log_count++;

    return inode->id;
}

int read_file(struct simplefs *fs, const char *name, int uid, char *buffer, int max_len) {
    for (int i = 0; i < fs->dir_count; i++) {
        if (strcmp(fs->directory[i].name, name) == 0) {
            struct inode *inode = &fs->inodes[fs->directory[i].inode_id];

            // Check permissions
            if (inode->owner_uid != uid && !(inode->permissions[4] == 'r')) {
                return -1; // Permission denied
            }

            // Decrypt data
            int block_id = inode->blocks[0];
            for (int j = 0; j < inode->size && j < max_len; j++) {
                buffer[j] = fs->blocks[block_id][j] ^ 0x55;
            }
            buffer[inode->size] = '\0';

            // Log operation
            struct log_entry *log = &fs->logs[fs->log_count % MAX_LOGS];
            snprintf(log->operation, MAX_NAME, "Read file %s by UID %d", name, uid);
            log->timestamp = time(NULL);
            log->hash = inode->id ^ (int)log->timestamp;
            fs->log_count++;

            return inode->size;
        }
    }

    return -1; // File not found
}

int create_hard_link(struct simplefs *fs, const char *existing_name, const char *new_name, int uid) {
    for (int i = 0; i < fs->dir_count; i++) {
        if (strcmp(fs->directory[i].name, existing_name) == 0) {
            struct inode *inode = &fs->inodes[fs->directory[i].inode_id];

            if (inode->owner_uid != uid && !(inode->permissions[7] == 'w')) return -1;

            inode->ref_count++;

            struct dir_entry *entry = &fs->directory[fs->dir_count++];
            strncpy(entry->name, new_name, MAX_NAME);
            entry->inode_id = inode->id;
            entry->is_soft_link = 0;

            struct log_entry *log = &fs->logs[fs->log_count % MAX_LOGS];
            snprintf(log->operation, MAX_NAME, "Created hard link %s to %s by UID %d", new_name, existing_name, uid);
            log->timestamp = time(NULL);
            log->hash = inode->id ^ (int)log->timestamp;
            fs->log_count++;

            return 0;
        }
    }

    return -1;
}

int create_soft_link(struct simplefs *fs, const char *existing_name, const char *new_name, int uid) {
    struct dir_entry *entry = &fs->directory[fs->dir_count++];
    strncpy(entry->name, new_name, MAX_NAME);
    strncpy(entry->link_path, existing_name, MAX_NAME);
    entry->is_soft_link = 1;

    struct log_entry *log = &fs->logs[fs->log_count % MAX_LOGS];
    snprintf(log->operation, MAX_NAME, "Created soft link %s to %s by UID %d", new_name, existing_name, uid);
    log->timestamp = time(NULL);
    log->hash = (int)log->timestamp;
    fs->log_count++;

    return 0;
}

void print_logs(struct simplefs *fs) {
    printf("Filesystem Logs:\n");
    for (int i = 0; i < fs->log_count && i < MAX_LOGS; i++) {
        printf("[%ld] %s (Hash: %u)\n",
               fs->logs[i].timestamp,
               fs->logs[i].operation,
               fs->logs[i].hash);
    }
}
