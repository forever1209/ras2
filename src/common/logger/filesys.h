#ifndef __ras_base_filesys_filesys_H
#define __ras_base_filesys_filesys_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define mkdir(dir, mode) _mkdir(dir)  // Windows下忽略mode
#endif

// 检查文件或文件夹是否存在
static bool filesys_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0);
}

// 检查是否是文件夹
static bool filesys_is_dir(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

// 检查是否是文件
static bool filesys_is_file(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

// 创建文件夹（递归创建多级目录）
static bool filesys_mkdir(const char *path) {
    if (filesys_exists(path)) {
        return filesys_is_dir(path);
    }

    char *tmp = strdup(path);
    char *p = tmp;
    bool success = true;

    // 逐级创建目录
    while (*p != '\0') {
        if (*p == '/' || *p == '\\') {
            *p = '\0';  // 临时截断路径
            if (!filesys_exists(tmp) && mkdir(tmp, 0755) != 0) {
                success = false;
                break;
            }
            *p = '/';  // 恢复路径分隔符
        }
        p++;
    }

    // 创建最后一级目录
    if (success && !filesys_exists(tmp)) {
        success = (mkdir(tmp, 0755) == 0);
    }

    free(tmp);
    return success;
}

// 删除文件
static bool filesys_rm_file(const char *path) {
    return (unlink(path) == 0);
}

// 删除空文件夹
static bool filesys_rm_dir(const char *path) {
    return (rmdir(path) == 0);
}

// 递归删除文件夹及其内容
static bool filesys_rm_tree(const char *path) {
    if (!filesys_exists(path)) return true;

    if (filesys_is_file(path)) {
        return filesys_rm_file(path);
    }

    DIR *dir = opendir(path);
    if (!dir) return false;

    struct dirent *entry;
    bool success = true;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char subpath[1024];
        snprintf(subpath, sizeof(subpath), "%s/%s", path, entry->d_name);

        if (entry->d_type == DT_DIR) {
            success = filesys_rm_tree(subpath);
        } else {
            success = (unlink(subpath) == 0);
        }

        if (!success) break;
    }
    closedir(dir);

    // 删除空目录
    return success && (rmdir(path) == 0);
}

// 读取文件内容（返回动态分配的字符串，需调用者free）
static char *filesys_read_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *buffer = (char *)malloc(size + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    fread(buffer, 1, size, fp);
    buffer[size] = '\0';
    fclose(fp);

    return buffer;
}

// 写入文件内容（覆盖模式）
static bool filesys_write_file(const char *path, const char *content) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return false;

    size_t len = strlen(content);
    bool success = (fwrite(content, 1, len, fp) == len);
    fclose(fp);

    return success;
}

// 复制文件
static bool filesys_copy_file(const char *src, const char *dst) {
    FILE *src_fp = fopen(src, "rb");
    if (!src_fp) return false;

    FILE *dst_fp = fopen(dst, "wb");
    if (!dst_fp) {
        fclose(src_fp);
        return false;
    }

    char buffer[4096];
    size_t bytes;
    bool success = true;

    while ((bytes = fread(buffer, 1, sizeof(buffer), src_fp)) > 0) {
        if (fwrite(buffer, 1, bytes, dst_fp) != bytes) {
            success = false;
            break;
        }
    }

    fclose(src_fp);
    fclose(dst_fp);
    return success;
}

#endif // __ras_base_filesys_filesys_H