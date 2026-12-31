// Build reusable animation tracks without opening any health or music files.
#include "core.h"
int encode(NSURL *, int, int, void (^)(double), int bitrate = 0);

int main(int argc, char **argv) {
    @autoreleasepool {
        if ((argc != 3 && argc != 4) || (strcmp(argv[1], "intro") && strcmp(argv[1], "plate"))) {
            fprintf(stderr, "Usage: Assets intro|plate OUTPUT.mp4 [--web]\n");
            return 2;
        }
        report::textless = true;
        report::hasBody = !strcmp(argv[1], "plate");
        NSURL *target = [NSURL fileURLWithPath:@(argv[2])];
        return encode(target, report::hasBody ? 2352 : 505, 1080, ^(double){}, argc == 4 && !strcmp(argv[3],"--web") ? 2800000 : 0);
    }
}
