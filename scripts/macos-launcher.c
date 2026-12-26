#include <libgen.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv) {
    char raw[PATH_MAX];
    char self[PATH_MAX];
    char game[PATH_MAX];
    char assets[PATH_MAX];
    char data[PATH_MAX];

    uint32_t size = sizeof raw;
    const char* home = getenv("HOME");
    (void)argc;

    if (!home || _NSGetExecutablePath(raw, &size) != 0 || !realpath(raw, self)) {
        return 1;
    }

    const char* dir = dirname(self);
    snprintf(game, sizeof game, "%s/Chess++GUI-bin", dir);
    snprintf(assets, sizeof assets, "%s/../Resources", dir);
    snprintf(data, sizeof data, "%s/Library/Application Support/Chess++", home);

    mkdir(data, 0755);
    if (chdir(data) != 0) {
        perror(data);
        return 1;
    }

    unlink("Resources");
    if (symlink(assets, "Resources") != 0) {
        perror("Resources");
        return 1;
    }

    execv(game, argv);
    perror(game);

    return 1;
}
