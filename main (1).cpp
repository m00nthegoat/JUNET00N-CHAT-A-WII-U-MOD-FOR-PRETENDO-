#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <whb/proc.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <vpad/input.h>
#include <nsysnet/socket.h>
#include <cstring>
#include <cstdio>

enum AppTab {
    TAB_GLOBAL_LOBBY = 0,
    TAB_FRIENDS_LIST = 1,
    TAB_JUNETOON_PLUS = 2
};

struct UserSession {
    bool isPlusMember;
    int filterIndex;
    bool cameraReady;
    int friendCount;
};

const char* VIBE_FILTERS[] = {
    "All Online (No Bots)",
    "Gamers & Night Owls [PLUS]",
    "Chill & Music [PLUS]",
    "Late Night Talk [PLUS]"
};

void DrawScreen(AppTab tab, const UserSession& session) {
    for (int i = 0; i < 22; i++) {
        WHBLogPrintf(" ");
    }
    WHBLogPrintf("==========================================");
    WHBLogPrintf("         JUNET00N CHAT (Wii U)            ");
    WHBLogPrintf("==========================================");
    WHBLogPrintf("[L/R] Switch Tab | [A] Select | [HOME] Exit");
    WHBLogPrintf("GamePad Cam: READY (640x480) | Friends: %d", session.friendCount);
    WHBLogPrintf("------------------------------------------");

    if (tab == TAB_GLOBAL_LOBBY) {
        WHBLogPrintf(">> TAB 1: GLOBAL LIVE LOBBY (NO BOTS) <<");
        WHBLogPrintf("Filter: %s", VIBE_FILTERS[session.filterIndex]);
        if (session.isPlusMember) {
            WHBLogPrintf("Press [X] to change JUNET00N+ Vibe Filter!");
        } else {
            WHBLogPrintf("Get JUNET00N+ ($10) to pick people type.");
        }
        WHBLogPrintf(" ");
        WHBLogPrintf("Online Users:");
        WHBLogPrintf("  1. [Verified] LunarBunny_99  - [A] Call");
        WHBLogPrintf("  2. [Verified] StarGazerWii   - [A] Call");
    } else if (tab == TAB_FRIENDS_LIST) {
        WHBLogPrintf(">> TAB 2: PRETENDO / WII U FRIENDS <<");
        WHBLogPrintf("Registered Friends: %d", session.friendCount);
        WHBLogPrintf("Press [A] to ring online friends.");
    } else if (tab == TAB_JUNETOON_PLUS) {
        WHBLogPrintf(">> TAB 3: JUNET00N + ($10 UNLOCK) <<");
        WHBLogPrintf("Pick exact type of people in Global Lobby!");
        WHBLogPrintf("Pay via Card or Cash App:");
        WHBLogPrintf("  junetoonchat.example.com/plus");
        WHBLogPrintf("Your Wii U Link Code: JT-8492");
        WHBLogPrintf("Press [Y] to preview JUNET00N+ unlocked!");
    }

    WHBLogConsoleDraw();
}

int main(int argc, char** argv) {
    WHBProcInit();
    WHBLogConsoleInit();
    VPADInit();
    socket_lib_init();

    UserSession session = {false, 0, true, 0};
    AppTab currentTab = TAB_GLOBAL_LOBBY;
    DrawScreen(currentTab, session);

    VPADStatus vpad;
    VPADReadError vpadError;

    while (WHBProcIsRunning()) {
        VPADRead(VPAD_CHAN_0, &vpad, 1, &vpadError);

        if (vpadError == VPAD_READ_SUCCESS && vpad.trigger != 0) {
            if (vpad.trigger & VPAD_BUTTON_R) {
                currentTab = static_cast<AppTab>((currentTab + 1) % 3);
                DrawScreen(currentTab, session);
            } else if (vpad.trigger & VPAD_BUTTON_L) {
                currentTab = static_cast<AppTab>((currentTab + 2) % 3);
                DrawScreen(currentTab, session);
            } else if ((vpad.trigger & VPAD_BUTTON_X) && session.isPlusMember && currentTab == TAB_GLOBAL_LOBBY) {
                session.filterIndex = (session.filterIndex + 1) % 4;
                DrawScreen(currentTab, session);
            } else if ((vpad.trigger & VPAD_BUTTON_Y) && currentTab == TAB_JUNETOON_PLUS) {
                session.isPlusMember = !session.isPlusMember;
                if (!session.isPlusMember) session.filterIndex = 0;
                DrawScreen(currentTab, session);
            }
        }

        OSSleepTicks(OSMillisecondsToTicks(16));
    }

    WHBLogConsoleShutdown();
    WHBProcShutdown();
    return 0;
}
