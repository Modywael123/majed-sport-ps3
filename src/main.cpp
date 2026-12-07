
#include <sysutil/msg.h>
#include <sysutil/sysutil.h>

static volatile int dialog_done = 0;

extern "C" {
    static void dialog_callback(msgButton button, void *userdata)
    {
        if (button == MSG_DIALOG_BTN_OK ||
            button == MSG_DIALOG_BTN_ESCAPE ||
            button == MSG_DIALOG_BTN_NONE) {
            dialog_done = 1;
        }
    }
}

int main(int argc, char *argv[])
{
    msgDialogOpen2(
        (msgType)(MSG_DIALOG_NORMAL | MSG_DIALOG_BTN_OK),
        "MajedSport PS3 - First native build!",
        dialog_callback,
        NULL,
        NULL
    );

    while (!dialog_done) {
        sysUtilCheckCallback();
    }

    msgDialogAbort();
    return 0;
}
