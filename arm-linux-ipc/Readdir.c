#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static char type_char(unsigned char type)
{
    switch (type)
    {
    case DT_BLK:
        return 'b';
    case DT_CHR:
        return 'c';
    case DT_DIR:
        return 'd';
    case DT_FIFO:
        return 'p';
    case DT_LNK:
        return 'l';
    case DT_REG:
        return '-';
    case DT_SOCK:
        return 's';
    case DT_UNKNOWN:
        return 'u';
    default:
        return '?';
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("usage: %s dir\n", argv[0]);
        return 1;
    }

    DIR *dirp = opendir(argv[1]);
    if (dirp == NULL)
    {
        fprintf(stderr, "opendir %s: %s\n", argv[1], strerror(errno));
        return 1;
    }

    struct dirent *dp;
    while ((dp = readdir(dirp)) != NULL)
    {
        struct stat st;
        char t = type_char(dp->d_type);

        if (fstatat(dirfd(dirp), dp->d_name, &st,
                    AT_SYMLINK_NOFOLLOW) == -1)
        {
            fprintf(stderr, "stat %s: %s\n", dp->d_name, strerror(errno));
            continue;
        }

        printf("%8lu %c %10lld %s\n",
               (unsigned long)dp->d_ino,
               t,
               (long long)st.st_size,
               dp->d_name);
    }

    closedir(dirp);
    return 0;
}
