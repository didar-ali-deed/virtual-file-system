#include "../include/vfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

Node* root = NULL;
Node* current = NULL;

static int valid_entry_name(const char *name) {
    return name != NULL && name[0] != '\0' && strlen(name) < MAX_NAME_LEN &&
           strcmp(name, ".") != 0 && strcmp(name, "..") != 0 && strchr(name, '/') == NULL;
}
static int is_descendant_or_self(const Node *node, const Node *ancestor) {
    for (const Node *cursor = node; cursor != NULL; cursor = cursor->parent)
        if (cursor == ancestor) return 1;
    return 0;
}
static void clear_links_to_subtree(Node *scan, const Node *doomed) {
    if (scan == NULL || scan->type != DIR_TYPE) return;
    for (int i = 0; i < scan->child_count; i++) {
        Node *child = scan->children[i];
        if (child->type == SYMLINK_TYPE && child->content.link_target != NULL &&
            is_descendant_or_self(child->content.link_target, doomed))
            child->content.link_target = NULL;
        else if (child->type == DIR_TYPE)
            clear_links_to_subtree(child, doomed);
    }
}

void format_permissions(int perm, char* out) {
    out[0] = (perm & 0400) ? 'r' : '-';
    out[1] = (perm & 0200) ? 'w' : '-';
    out[2] = (perm & 0100) ? 'x' : '-';
    out[3] = (perm & 0040) ? 'r' : '-';
    out[4] = (perm & 0020) ? 'w' : '-';
    out[5] = (perm & 0010) ? 'x' : '-';
    out[6] = (perm & 0004) ? 'r' : '-';
    out[7] = (perm & 0002) ? 'w' : '-';
    out[8] = (perm & 0001) ? 'x' : '-';
    out[9] = '\0';
}


void init_fs(void) {
    root = (Node*)calloc(1, sizeof(Node));
    if (root == NULL) { current = NULL; return; }
    snprintf(root->name, sizeof(root->name), "/");
    root->type = DIR_TYPE;
    snprintf(root->owner, sizeof(root->owner), "root");
    root->permissions = 0755;
    root->created = root->modified = time(NULL);
    current = root;
}

void mkdir_vfs(const char* name) {
    if (current == NULL || !valid_entry_name(name)) {
        printf("Invalid directory name.\n");
        return;
    }
    if (current->child_count >= MAX_CHILDREN) {
        printf("Directory full!\n");
        return;
    }

    Node* dir = (Node*)calloc(1, sizeof(Node));
    if (dir == NULL) { printf("Out of memory.\n"); return; }
    snprintf(dir->name, sizeof(dir->name), "%s", name);
    dir->type = DIR_TYPE;
    snprintf(dir->owner, sizeof(dir->owner), "user");
    dir->permissions = 0755;
    dir->created = dir->modified = time(NULL);
    dir->parent = current;
    dir->child_count = 0;
    memset(&dir->content, 0, sizeof(dir->content));


    current->children[current->child_count++] = dir;
}

void touch_vfs(const char* name) {
    if (current == NULL || !valid_entry_name(name)) {
        printf("Invalid file name.\n");
        return;
    }
    if (current->child_count >= MAX_CHILDREN) {
        printf("Directory full!\n");
        return;
    }

    Node* file = (Node*)calloc(1, sizeof(Node));
    if (file == NULL) { printf("Out of memory.\n"); return; }
    snprintf(file->name, sizeof(file->name), "%s", name);
    file->type = FILE_TYPE;
    snprintf(file->owner, sizeof(file->owner), "user");
    file->permissions = 0644;
    file->created = file->modified = time(NULL);
    file->parent = current;
    file->child_count = 0;
    file->content.file_content = strdup("");
    if (file->content.file_content == NULL) { free(file); printf("Out of memory.\n"); return; }
    current->children[current->child_count++] = file;
}

void ls_vfs() {
    for (int i = 0; i < current->child_count; i++) {
        Node* node = current->children[i];
        Node* display_node = node;

        char type = (node->type == DIR_TYPE) ? 'd' :
                    (node->type == SYMLINK_TYPE) ? 'l' : '-';

        // Dereference symlink if it points to a directory (for size/display)
        if (node->type == SYMLINK_TYPE) {
            Node* target = node->content.link_target;
            if (target && target->type == DIR_TYPE) {
                display_node = target;
            }
        }

        char perms[10];
        format_permissions(display_node->permissions, perms);

        char time_buf[20];
        struct tm* tm_info = localtime(&display_node->modified);
        strftime(time_buf, 20, "%b %d %H:%M", tm_info);

        printf("%c%s %s %s %s",
               type, perms, display_node->owner, time_buf, node->name);

        // Show symlink arrow
        if (node->type == SYMLINK_TYPE) {
            Node* target = node->content.link_target;
            printf(" -> %s", target ? target->name : "(null)");
        }

        printf("\n");
    }
}


void cd_vfs(const char* name) {
    if (strcmp(name, ".") == 0) return;

    if (strcmp(name, "..") == 0) {
        if (current->parent != NULL)
            current = current->parent;
        return;
    }

    const char* actual_name = name;

    if (strncmp(name, "./", 2) == 0) {
        actual_name = name + 2;
    }

    for (int i = 0; i < current->child_count; i++) {
        Node* child = current->children[i];

        if (strcmp(child->name, actual_name) == 0) {
            // If symbolic link to directory, follow it
            if (child->type == SYMLINK_TYPE) {
                Node* target = child->content.link_target;
                if (target != NULL && target->type == DIR_TYPE) {
                    current = target;
                    return;
                } else {
                    printf("Symlink is not a directory.\n");
                    return;
                }
            }

            if (child->type == DIR_TYPE) {
                current = child;
                return;
            } else {
                printf("%s is not a directory.\n", actual_name);
                return;
            }
        }
    }

    printf("Directory not found: %s\n", name);
}



void remove_node(Node* node) {
    if (node->type == DIR_TYPE) {
        for (int i = 0; i < node->child_count; i++) {
            remove_node(node->children[i]);
        }
    }

    if (node->type == FILE_TYPE)
    free(node->content.file_content);
    free(node);
}

void remove_child(Node* parent, int index) {
    for (int i = index; i < parent->child_count - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }
    parent->child_count--;
}

void rmdir_vfs(const char* name) {
    for (int i = 0; i < current->child_count; i++) {
        Node* child = current->children[i];
        if (child->type == DIR_TYPE && strcmp(child->name, name) == 0) {
            if (child->child_count > 0) {
                printf("Directory not empty: %s\n", name);
                return;
            }

            clear_links_to_subtree(root, child);
            remove_node(child);
            remove_child(current, i);
            return;
        }
    }

    printf("Directory not found: %s\n", name);
}

void rm_vfs(const char* name) {
    if (current == NULL) return;
    for (int i = 0; i < current->child_count; i++) {
        Node* child = current->children[i];
        if (strcmp(child->name, name) == 0) {
            if (child->type == DIR_TYPE && is_descendant_or_self(current, child)) {
                printf("Cannot remove a directory containing the current working directory.\n");
                return;
            }
            clear_links_to_subtree(root, child);
            remove_node(child);
            remove_child(current, i);
            return;
        }
    }
    printf("File or directory not found: %s\n", name);
}

Node* clone_node(Node* original) {
    if (original == NULL) return NULL;
    Node* copy = (Node*)calloc(1, sizeof(Node));
    if (copy == NULL) return NULL;
    snprintf(copy->name, sizeof(copy->name), "%s", original->name);
    copy->type = original->type;
    snprintf(copy->owner, sizeof(copy->owner), "%s", original->owner);
    copy->permissions = original->permissions;
    copy->created = copy->modified = time(NULL);
    copy->child_count = 0;
    copy->parent = NULL;

    if (original->type == FILE_TYPE) {
        copy->content.file_content = strdup(original->content.file_content ? original->content.file_content : "");
        if (copy->content.file_content == NULL) { free(copy); return NULL; }
    } else if (original->type == SYMLINK_TYPE) {
        copy->content.link_target = original->content.link_target;
    } else {
        for (int i = 0; i < original->child_count; i++) {
            Node* child_copy = clone_node(original->children[i]);
            if (child_copy == NULL) { remove_node(copy); return NULL; }
            child_copy->parent = copy;
            copy->children[copy->child_count++] = child_copy;
        }
    }
    return copy;
}

void cp_vfs(const char* src_name, const char* dest_name) {
    if (current == NULL || !valid_entry_name(dest_name)) { printf("Invalid destination name.\n"); return; }
    if (current->child_count >= MAX_CHILDREN) { printf("Directory full!\n"); return; }
    for (int i = 0; i < current->child_count; i++) {
        Node* src = current->children[i];
        if (strcmp(src->name, src_name) == 0) {
            Node* copy = clone_node(src);
            if (copy == NULL) { printf("Unable to copy entry: out of memory.\n"); return; }
            snprintf(copy->name, sizeof(copy->name), "%s", dest_name);
            copy->parent = current;
            current->children[current->child_count++] = copy;
            return;
        }
    }

    printf("Source not found: %s\n", src_name);
}

void mv_vfs(const char* src_name, const char* dest_name) {
    if (current == NULL || !valid_entry_name(dest_name)) { printf("Invalid destination name.\n"); return; }
    for (int i = 0; i < current->child_count; i++) {
        Node* src = current->children[i];
        if (strcmp(src->name, src_name) == 0) {
            snprintf(src->name, sizeof(src->name), "%s", dest_name);
            src->modified = time(NULL);
            return;
        }
    }

    printf("Source not found: %s\n", src_name);
}
void chmod_vfs(const char* name, int mode) {
    for (int i = 0; i < current->child_count; i++) {
        Node* child = current->children[i];
        if (strcmp(child->name, name) == 0) {
            child->permissions = mode;
            child->modified = time(NULL);
            return;
        }
    }

    printf("File or directory not found: %s\n", name);
}

void chown_vfs(const char* name, const char* owner) {
    if (owner == NULL || owner[0] == '\0' || strlen(owner) >= sizeof(((Node*)0)->owner)) {
        printf("Invalid owner name.\n");
        return;
    }
    for (int i = 0; i < current->child_count; i++) {
        Node* child = current->children[i];
        if (strcmp(child->name, name) == 0) {
            snprintf(child->owner, sizeof(child->owner), "%s", owner);
            child->modified = time(NULL);
            return;
        }
    }

    printf("File or directory not found: %s\n", name);
}

void pwd_vfs(void) {
    Node *nodes[1024];
    size_t count = 0;
    for (Node *node = current; node != NULL && node->parent != NULL; node = node->parent) {
        if (count == sizeof(nodes) / sizeof(nodes[0])) {
            printf("Path is too deep to display safely.\n");
            return;
        }
        nodes[count++] = node;
    }

    char path[1024];
    size_t used = 0;
    path[used++] = '/';
    for (size_t i = count; i > 0; i--) {
        size_t length = strlen(nodes[i - 1]->name);
        if (used + length + (i > 1 ? 1 : 0) >= sizeof(path)) {
            printf("Path is too long to display safely.\n");
            return;
        }
        memcpy(path + used, nodes[i - 1]->name, length);
        used += length;
        if (i > 1) path[used++] = '/';
    }
    path[used] = '\0';
    printf("%s\n", path);
}

void find_recursive(Node *node, const char *name, const char *path) {
    if (node == NULL) return;
    char current_path[1024];
    int written = snprintf(current_path, sizeof(current_path), "%s/%s", path, node->name);
    if (written < 0 || (size_t)written >= sizeof(current_path)) return;

    if (strcmp(node->name, name) == 0)
        printf("Found: %s\n", current_path);

    if (node->type == DIR_TYPE) {
        for (int i = 0; i < node->child_count; i++)
            find_recursive(node->children[i], name, current_path);
    }
}

void find_vfs(const char *name) {
    if (current == NULL || name == NULL) return;
    find_recursive(current, name, "");
}

void ln_vfs(const char* target_name, const char* link_name) {
    if (current == NULL || !valid_entry_name(link_name)) { printf("Invalid symbolic link name.\n"); return; }
    for (int i = 0; i < current->child_count; i++) {
        Node* target = current->children[i];
        if (strcmp(target->name, target_name) == 0) {
            if (current->child_count >= MAX_CHILDREN) {
                printf("Directory full!\n");
                return;
            }

            Node* link = (Node*)calloc(1, sizeof(Node));
            if (link == NULL) { printf("Out of memory.\n"); return; }
            snprintf(link->name, sizeof(link->name), "%s", link_name);
            link->type = SYMLINK_TYPE;
            snprintf(link->owner, sizeof(link->owner), "user");
            link->permissions = 0777;
            link->created = link->modified = time(NULL);
            link->parent = current;
            link->child_count = 0;
            link->content.link_target = target;
            current->children[current->child_count++] = link;
            return;
        }
    }

    printf("Target not found: %s\n", target_name);
}
int calculate_size(Node* node) {
    int size = BLOCK_SIZE;

    if (node->type == FILE_TYPE && node->content.file_content != NULL) {
        return BLOCK_SIZE;
    }

    if (node->type == DIR_TYPE) {
        for (int i = 0; i < node->child_count; i++) {
            size += calculate_size(node->children[i]);
        }
    }

    return size;
}


void df_vfs() {
    int used = calculate_size(root);
    printf("Total disk: 1MB\n");
    printf("Used: %.2f KB\n", used / 1024.0);
    printf("Free: %.2f KB\n", (1024.0 - (used / 1024.0)));
}

void du_vfs(const char* name) {
    for (int i = 0; i < current->child_count; i++) {
        Node* node = current->children[i];
        if (strcmp(node->name, name) == 0) {
            int size = calculate_size(node);
            printf("Size of %s: %.2f KB\n", name, size / 1024.0);
            return;
        }
    }

    printf("File or directory not found: %s\n", name);
}

void write_node(FILE* fp, Node* node) {
    fprintf(fp, "%s %d %s %o %ld %d\n",
            node->name, node->type, node->owner,
            node->permissions, node->modified, node->child_count);

    if (node->type == FILE_TYPE && node->content.file_content != NULL)
        fprintf(fp, "%s\n", node->content.file_content);
    else if (node->type == SYMLINK_TYPE)
        fprintf(fp, "%s\n", node->content.link_target ? node->content.link_target->name : "");
    for (int i = 0; i < node->child_count; i++) {
        write_node(fp, node->children[i]);
    }
    fprintf(fp, "#\n"); // marks end of children
}

void save_fs(const char* filename) {
    FILE* fp = fopen(filename, "w");
    if (!fp) {
        printf("Failed to save file system.\n");
        return;
    }
    write_node(fp, root);
    fclose(fp);
    printf("File system saved to %s\n", filename);
}

static void free_unresolved_tree(Node *node) {
    if (node == NULL) return;
    if (node->type == DIR_TYPE) {
        for (int i = 0; i < node->child_count; i++)
            free_unresolved_tree(node->children[i]);
    }
    if (node->type == FILE_TYPE || node->type == SYMLINK_TYPE)
        free(node->content.file_content);
    free(node);
}

static int read_line_value(FILE *fp, char *buffer, size_t capacity) {
    if (fgets(buffer, (int)capacity, fp) == NULL) return 0;
    size_t length = strlen(buffer);
    if (length == 0 || buffer[length - 1] != '\n') return 0;
    buffer[length - 1] = '\0';
    return 1;
}

static Node* read_node(FILE *fp, Node *parent, unsigned int depth) {
    if (depth > 1024) return NULL;

    char name[MAX_NAME_LEN];
    char owner[32];
    int type, permissions, children;
    long modified;

    if (fscanf(fp, "%63s %d %31s %o %ld %d", name, &type, owner,
               &permissions, &modified, &children) != 6)
        return NULL;
    if (fgetc(fp) != '\n') return NULL;
    if (type < FILE_TYPE || type > SYMLINK_TYPE ||
        permissions < 0 || permissions > 0777 ||
        children < 0 || children > MAX_CHILDREN)
        return NULL;
    if (parent == NULL) {
        if (strcmp(name, "/") != 0 || type != DIR_TYPE) return NULL;
    } else if (!valid_entry_name(name)) {
        return NULL;
    }
    if (type != DIR_TYPE && children != 0) return NULL;

    Node *node = (Node*)calloc(1, sizeof(Node));
    if (node == NULL) return NULL;
    snprintf(node->name, sizeof(node->name), "%s", name);
    snprintf(node->owner, sizeof(node->owner), "%s", owner);
    node->type = (NodeType)type;
    node->permissions = permissions;
    node->created = node->modified = (time_t)modified;
    node->parent = parent;

    if (type == FILE_TYPE || type == SYMLINK_TYPE) {
        char value[1024];
        if (!read_line_value(fp, value, sizeof(value)) ||
            (type == SYMLINK_TYPE && strlen(value) >= MAX_NAME_LEN)) {
            free_unresolved_tree(node);
            return NULL;
        }
        node->content.file_content = strdup(value);
        if (node->content.file_content == NULL) {
            free_unresolved_tree(node);
            return NULL;
        }
    }

    for (int i = 0; i < children; i++) {
        Node *child = read_node(fp, node, depth + 1);
        if (child == NULL) {
            free_unresolved_tree(node);
            return NULL;
        }
        node->children[node->child_count++] = child;
    }

    char marker[4];
    if (fgets(marker, sizeof(marker), fp) == NULL ||
        (strcmp(marker, "#\n") != 0 && strcmp(marker, "#\r\n") != 0)) {
        free_unresolved_tree(node);
        return NULL;
    }
    return node;
}

static void resolve_symlinks(Node *node) {
    if (node == NULL) return;
    if (node->type == SYMLINK_TYPE && node->content.file_content != NULL) {
        char *target_name = node->content.file_content;
        Node *target = NULL;
        if (node->parent != NULL) {
            for (int i = 0; i < node->parent->child_count; i++) {
                Node *sibling = node->parent->children[i];
                if (sibling != node && strcmp(sibling->name, target_name) == 0) {
                    target = sibling;
                    break;
                }
            }
        }
        free(target_name);
        node->content.link_target = target;
    }
    for (int i = 0; i < node->child_count; i++)
        resolve_symlinks(node->children[i]);
}

void load_fs(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Failed to load file system.\n");
        return;
    }

    Node *loaded_root = read_node(fp, NULL, 0);
    fclose(fp);
    if (loaded_root == NULL || loaded_root->type != DIR_TYPE) {
        free_unresolved_tree(loaded_root);
        printf("Invalid or corrupted file system image; current state was not changed.\n");
        return;
    }

    resolve_symlinks(loaded_root);
    if (root != NULL) remove_node(root);
    root = loaded_root;
    current = root;
    printf("File system loaded from %s\n", filename);
}
