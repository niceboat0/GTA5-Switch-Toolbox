#pragma once
#include <stddef.h>
#define NX_LIMIT (16u * 1024u * 1024u)
typedef struct {
    char slot[16];
    char save_path[640];
    char header_path[640];
    char title[128];
    char progress[24];
    char header_name[16];
    long long size;
    int present;
    int header_ok;
} NxTargetSave;
int nx_export(const char *source, const char *root, int slot, char *message, size_t cap);
int nx_export_replace(const char *source, const char *root, int slot, char *message, size_t cap);
int nx_find_profile(char *profile, size_t cap);
int nx_scan_profile(const char *profile, NxTargetSave *out, int cap);
int nx_install_slot(const char *profile, const char *export_root, int slot,
                    const char *backup_root, char *message, size_t cap);

void nx_source_meta(const char *,char *,size_t,char *,size_t);
int nx_repair_profile(const char *,const char *,char *,size_t);
int nx_slot_name(const char *);
