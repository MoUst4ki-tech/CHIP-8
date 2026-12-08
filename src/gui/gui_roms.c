#include <dirent.h>
#include <sys/stat.h>
#include "gui.h"

static bool has_ch8_extension(const char *name)
{
    size_t len = strlen(name);

    return len > 4 && strcmp(name + len - 4, ".ch8") == 0;
}

static int compare_roms(const void *a, const void *b)
{
    const GuiRomEntry *ra = (const GuiRomEntry *)a;
    const GuiRomEntry *rb = (const GuiRomEntry *)b;

    return strcmp(ra->label, rb->label);
}

static void build_label(char *dst, size_t dst_size, const char *prefix,
                        const char *filename)
{
    size_t base_len = strlen(filename) - 4;

    if (prefix[0] != '\0')
        snprintf(dst, dst_size, "[%s] %.*s", prefix, (int)base_len, filename);
    else
        snprintf(dst, dst_size, "%.*s", (int)base_len, filename);
}

static void scan_dir_recursive(GuiRomList *list, const char *dir_path,
                               const char *prefix)
{
    DIR *dir = opendir(dir_path);

    if (dir == NULL)
        return;

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && list->count < GUI_MAX_ROMS) {
        if (ent->d_name[0] == '.')
            continue;

        char full[GUI_PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", dir_path, ent->d_name);

        struct stat st;
        if (stat(full, &st) != 0)
            continue;

        if (S_ISDIR(st.st_mode)) {
            scan_dir_recursive(list, full, ent->d_name);
        } else if (S_ISREG(st.st_mode) && has_ch8_extension(ent->d_name)) {
            GuiRomEntry *entry = &list->entries[list->count++];
            snprintf(entry->path, sizeof(entry->path), "%s", full);
            build_label(entry->label, sizeof(entry->label), prefix, ent->d_name);
        }
    }
    closedir(dir);
}

void gui_scan_roms(GuiRomList *list, const char *root_dir)
{
    if (list == NULL)
        return;
    list->count = 0;
    if (root_dir == NULL)
        return;
    scan_dir_recursive(list, root_dir, "");
    if (list->count > 1)
        qsort(list->entries, (size_t)list->count, sizeof(GuiRomEntry), compare_roms);
}
