/* Some compilers hide POSIX functions (getopt) and
constants (PATH_MAX) unless explicitly ask for them which
causes "undefined" errors for those names.
It must come before any #include lines below, since the
header files check for it as soon as they load. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <time.h>

/* Making sure PATH_MAX works once again */

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* global settings set from the command line options */

int show_attributes = 0;   /* set to 1 when -S is used */

int size_filter_on = 0;    /* set to 1 when -s is used */
long size_limit = 0;       /* value that came after -s */

int pattern_filter_on = 0; /* set to 1 when -f is used */
char *pattern = NULL;      /* substring that came after -f */
int depth_limit = 0;       /* depth value that came after -f */

/* function pointer setup (like Figure 4.22) */

/* Every filter function has this same shape so we can call any of
   them through a single function pointer type. */

typedef int (*FilterFunc)(const char *name, struct stat *st, int depth);

/* Returns 1 if the file size is within the -s limit */

int filter_by_size(const char *name, struct stat *st, int depth) {
    (void)name;   /* not needed for this filter, avoids annoying warning */
    (void)depth;
    return st->st_size <= size_limit;
}

/* Returns 1 if the name contains the pattern AND depth is ok */

int filter_by_pattern(const char *name, struct stat *st, int depth) {
    (void)st;
    return (strstr(name, pattern) != NULL) && (depth <= depth_limit);
}

/* Holds the filters that are currently active */

FilterFunc active_filters[2];
int num_active_filters = 0;

/* Calls every active filter function through its pointer.
   A file must pass ALL active filters to be shown. */

int passes_all_filters(const char *name, struct stat *st, int depth) {
    for (int i = 0; i < num_active_filters; i++) {
        FilterFunc f = active_filters[i];   /* function pointer in use */
        if (!f(name, st, depth)) {
            return 0;
        }
    }
    return 1;
}

/* small helper functions */

/* Turns a file's mode bits into a string like -rwxr-xr-x */

void mode_to_perm_string(mode_t mode, char *buf) {
    buf[0] = S_ISDIR(mode) ? 'd' : (S_ISLNK(mode) ? 'l' : '-');
    buf[1] = (mode & S_IRUSR) ? 'r' : '-';
    buf[2] = (mode & S_IWUSR) ? 'w' : '-';
    buf[3] = (mode & S_IXUSR) ? 'x' : '-';
    buf[4] = (mode & S_IRGRP) ? 'r' : '-';
    buf[5] = (mode & S_IWGRP) ? 'w' : '-';
    buf[6] = (mode & S_IXGRP) ? 'x' : '-';
    buf[7] = (mode & S_IROTH) ? 'r' : '-';
    buf[8] = (mode & S_IWOTH) ? 'w' : '-';
    buf[9] = (mode & S_IXOTH) ? 'x' : '-';
    buf[10] = '\0';
}

/* Returns just the last part of a path */

const char *get_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Prints one line of output for a file/dir/symlink at the given depth */

void print_entry(const char *path, const char *name, struct stat *st, int depth) {
    
/* one tab per depth level deeper items are indented further */

    for (int i = 0; i < depth; i++) {
        printf("\t");
    }

    printf("%s", name);

    /* if it's a symbolic link show what it points to in parentheses */

    if (S_ISLNK(st->st_mode)) {
        char target[PATH_MAX];
        ssize_t len = readlink(path, target, sizeof(target) - 1);
        if (len != -1) {
            target[len] = '\0';
            printf(" (%s)", target);
        }
    }

    /* -S option: also show size permissions and last access time */

    if (show_attributes) {
        char perms[11];
        mode_to_perm_string(st->st_mode, perms);

        char timebuf[64];
        struct tm *tm_info = localtime(&st->st_atime);
        strftime(timebuf, sizeof(timebuf), "%b %d %H:%M:%S %Y", tm_info);

        long size = S_ISDIR(st->st_mode) ? 0 : (long)st->st_size;

        printf(" (%ld, %s, %s)", size, perms, timebuf);
    }

    printf("\n");
}

/* the recursive traversal */

void traverse(const char *path, const char *name, int depth) {
    struct stat st;

    /* lstat so that symbolic links are detected instead of
       followed this also prevents infinite loops on symlinked dirs */

    if (lstat(path, &st) == -1) {
        perror(path);
        return;
    }

    int is_dir = S_ISDIR(st.st_mode);

    /* Directories are always shown, since they are the structure of the
       hierarchy. Files must pass the -s / -f filters. */

    int should_print = is_dir ? 1 : passes_all_filters(name, &st, depth);

    if (should_print) {
        print_entry(path, name, &st, depth);
    }

    /* only recurse into real directories not into symlinks that
       happen to point at a directory */

    if (is_dir) {
        DIR *dir = opendir(path);
        if (dir == NULL) {
            perror(path);
            return;
        }

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {

            /* skip "." and ".." so it don't loop forever */

            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            char child_path[PATH_MAX];
            snprintf(child_path, sizeof(child_path), "%s/%s", path, entry->d_name);

            traverse(child_path, entry->d_name, depth + 1);
        }

        closedir(dir);
    }
}

/* main: parse the command line then start traversal */

int main(int argc, char *argv[]) {
    int opt;

    /* "S" takes no value "s:" and "f:" each require a value right after */

    while ((opt = getopt(argc, argv, "Ss:f:")) != -1) {
        switch (opt) {
            case 'S':
                show_attributes = 1;
                break;

            case 's':
                size_limit = atol(optarg);
                size_filter_on = 1;
                break;

            case 'f':
                pattern = optarg;

                /* -f needs a SECOND value depth right after the
                   pattern so get it manually from argv */

                if (optind < argc) {
                    depth_limit = atoi(argv[optind]);
                    optind++;
                } else {
                    fprintf(stderr, "Usage: %s [-S] [-s size] [-f pattern depth] [directory]\n", argv[0]);
                    exit(1);
                }
                pattern_filter_on = 1;
                break;

            default:
                fprintf(stderr, "Usage: %s [-S] [-s size] [-f pattern depth] [directory]\n", argv[0]);
                exit(1);
        }
    }

    /* build the list of active filters based on
       which options were actually used */

    if (size_filter_on) {
        active_filters[num_active_filters++] = filter_by_size;
    }
    if (pattern_filter_on) {
        active_filters[num_active_filters++] = filter_by_pattern;
    }

    /* whatever is left on the command line is the
       starting directory; otherwise default to the current directory */

    const char *start_path = (optind < argc) ? argv[optind] : ".";

    const char *start_name = (strcmp(start_path, ".") == 0) ? "." : get_basename(start_path);

    traverse(start_path, start_name, 0);

    return 0;
}
