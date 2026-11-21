// Own process fixture for launcher storage, locks and log failures; no PS2 code.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char **argv) {
    (void)argc;
    const char *mode = getenv("LAUNCH_FIXTURE_MODE");
    printf("[launch-fixture] executable=%s\n", argv[0]);
    fflush(stdout);
    if (mode && (strcmp(mode, "hold") == 0 || strcmp(mode, "timeout") == 0)) {
        const char *marker = getenv("LAUNCH_FIXTURE_STARTED");
        const char *release = getenv("LAUNCH_FIXTURE_RELEASE");
        FILE *file = marker ? fopen(marker, "w") : NULL;
        if (!file || !release) return 3;
        fprintf(file, "%d\n", (int)getpid());
        fclose(file);
        const struct timespec step = {0, 25000000};
        for (unsigned i = 0; i < 200 && access(release, F_OK); ++i) nanosleep(&step, NULL);
    }
    printf("[gpu] internal scale: requested=1 effective=1\n");
    printf("[ee] stopped after 1 frames, 1 cycles: %s\n",
           mode && strcmp(mode, "bad-log") == 0 ? "missing code at 0x100000" : "Exit");
    return 0;
}
