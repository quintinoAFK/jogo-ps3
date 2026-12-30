#include <stdio.h>
#include <unistd.h>
#include <io/pad.h>

int main(void) {
    padInfo info;
    padData data;
    ioPadInit(7);
    printf("Aperte START para sair\n");

    while (1) {
        ioPadGetInfo(&info);
        if (info.status[0]) {
            ioPadGetData(0, &data);
            if (data.BTN_START) break;
        }
        usleep(16000);
    }
    ioPadEnd();
    return 0;
}
