#include <pspuser.h>
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>

PSP_MODULE_INFO("APK2PSP Ari Test", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

int exit_callback(int arg1, int arg2, void *common) {
    sceKernelExitGame();
    return 0;
}

int callback_thread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback(
        "Exit Callback",
        exit_callback,
        NULL
    );

    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();

    return 0;
}

int setup_callbacks(void) {
    int thid = sceKernelCreateThread(
        "update_thread",
        callback_thread,
        0x11,
        0xFA0,
        0,
        0
    );

    if (thid >= 0) {
        sceKernelStartThread(thid, 0, 0);
    }

    return thid;
}

int main(void) {

    setup_callbacks();

    pspDebugScreenInit();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    SceCtrlData pad;

    int ariX = 5;
    int paused = 0;
    unsigned int previousButtons = 0;

    while (1) {

        sceCtrlReadBufferPositive(&pad, 1);

        if ((pad.Buttons & PSP_CTRL_LEFT) && ariX > 0) {
            ariX--;
        }

        if ((pad.Buttons & PSP_CTRL_RIGHT) && ariX < 60) {
            ariX++;
        }

        if ((pad.Buttons & PSP_CTRL_START) &&
            !(previousButtons & PSP_CTRL_START)) {
            paused = !paused;
        }

        previousButtons = pad.Buttons;

        pspDebugScreenClear();

        pspDebugScreenSetXY(0, 0);
        pspDebugScreenPrintf("APK2PSP - TESTE DE CONTROLES");

        pspDebugScreenSetXY(0, 2);
        pspDebugScreenPrintf("DIRECIONAL: MOVIMENTAR");

        pspDebugScreenSetXY(0, 3);
        pspDebugScreenPrintf("X: PULAR");

        pspDebugScreenSetXY(0, 4);
        pspDebugScreenPrintf("QUADRADO: PODER");

        pspDebugScreenSetXY(0, 5);
        pspDebugScreenPrintf("START: PAUSAR");

        if (paused) {

            pspDebugScreenSetXY(20, 10);
            pspDebugScreenPrintf("PAUSADO");

        } else {

            pspDebugScreenSetXY(ariX, 10);
            pspDebugScreenPrintf("Ari >^_^");

            if (pad.Buttons & PSP_CTRL_CROSS) {
                pspDebugScreenSetXY(0, 13);
                pspDebugScreenPrintf("PULO!");
            }

            if (pad.Buttons & PSP_CTRL_SQUARE) {
                pspDebugScreenSetXY(0, 14);
                pspDebugScreenPrintf("PODER ATIVADO!");
            }
        }

        sceDisplayWaitVblankStart();
    }

    return 0;
}
