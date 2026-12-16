#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <whb/proc.h>
#include <whb/log.h>
#include <whb/log_console.h>
#include <vpad/input.h>
#include <camera/camera.h>
#include <mic/mic.h>
#include <nn/fp.h>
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

CAMHandle InitGamePadCamera(bool* outReady) {
    CAMSetupInfo setupInfo;
    std::memset(&setupInfo, 0, sizeof(CAMSetupInfo));
    setupInfo.streamInfo.type = CAM_STREAM_TYPE_VIDEO;
    setupInfo.streamInfo.width = 640;
    setupInfo.streamInfo.height = 480;
    setupInfo.fps = CAM_FPS_30;
    setupInfo.mode.forceDrc = CAM_FORCE_DRC_ENABLE; // Built-in GamePad camera only

    CAMError err;
    CAMHandle handle = CAMInit(0, &setupInfo, &err);
    if (err == CAM_ERROR_NONE && CAMOpen(handle) == CAM_ERROR_NONE) {
        *outReady = true;
    } else {
        *outReady = false;
    }
    return handle;
}

void DrawScreen(AppTab tab, const UserSession& session) {
    WHBLogConsoleSetColor(0x0D0A24FF); // Deep starry night purple-blue
    WHBLogPrintf("\x1b[2J"); // Clear screen
    WHBLogPrintf("==========================================");
    WHBLogPrintf("         JUNET00N CHAT (Wii U)            ");
    WHBLogPrintf("==========================================");
    WHBLogPrintf("[L/R] Switch Tab | [A] Select | [HOME] Exit");
    WHBLogPrintf("GamePad Cam: %s | Friends Loaded: %d",
                 session.cameraReady ? "READY (640x480)" : "OFFLINE",
                 session.friendCount);
    WHBLogPrintf("------------------------------------------");

    if (tab == TAB_GLOBAL_LOBBY) {
        WHBLogPrintf(">> TAB 1: GLOBAL LIVE LOBBY (NO BOTS) <<");
        WHBLogPrintf("Current Filter: %s", VIBE_FILTERS[session.filterIndex]);
        if (session.isPlusMember) {
            WHBLogPrintf("Press [X] to cycle JUNET00N+ Vibe Filters!");
        } else {
            WHBLogPrintf("Upgrade to JUNET00N+ ($10) to pick people type.");
        }
        WHBLogPrintf("\nOnline Users in Lobby:");
        WHBLogPrintf("  1. [Verified] LunarBunny_99  - Press [A] to Call");
        WHBLogPrintf("  2. [Verified] StarGazerWii   - Press [A] to Call");
    } else if (tab == TAB_FRIENDS_LIST) {
        WHBLogPrintf(">> TAB 2: WII U FRIENDS LIST <<");
        if (session.friendCount == 0) {
            WHBLogPrintf("No registered Wii U friends found.");
        } else {
            WHBLogPrintf("Found %d friends! Press [A] to ring online friends.", session.friendCount);
        }
    } else if (tab == TAB_JUNETOON_PLUS) {
        WHBLogPrintf(">> TAB 3: JUNET00N + ($10 UNLOCK) <<");
        WHBLogPrintf("Unlock: Pick exact type of people in Global!");
        WHBLogPrintf("Pay via Card or Cash App at:");
        WHBLogPrintf("  https://example.com");
        WHBLogPrintf("Your Wii U Link Code: JT-8492");
        WHBLogPrintf("\n[DEV TEST] Press [Y] to preview JUNET00N+ unlocked!");
    }

    WHBLogConsoleDraw();
}

int main(int argc, char** argv) {
    WHBProcInit();
    WHBLogConsoleInit();
    VPADInit();
    socket_lib_init();

    UserSession session = {false, 0, false, 0};
    CAMHandle camHandle = InitGamePadCamera(&session.cameraReady);

    // Load Wii U Friends List
    nn::fp::Initialize();
    uint32_t count = 0;
    uint64_t pidList[100];
    if (nn::fp::GetFriendList(pidList, &count, 0, 100).IsSuccess()) {
        session.friendCount = static_cast<int>(count);
    }

    AppTab currentTab = TAB_GLOBAL_LOBBY;
    bool needsRedraw = true;

    VPADStatus vpad;
    VPADReadError vpadError;

    while (WHBProcIsRunning()) {
        VPADRead(VPAD_CHAN_0, &vpad, 1, &vpadError);

        if (vpadError == VPAD_READ_SUCCESS) {
            if (vpad.trigger & VPAD_BUTTON_R) {
                currentTab = static_cast<AppTab>((currentTab + 1) % 3);
                needsRedraw = true;
            }
            if (vpad.trigger & VPAD_BUTTON_L) {
                currentTab = static_cast<AppTab>((currentTab + 2) % 3);
                needsRedraw = true;
            }
            if ((vpad.trigger & VPAD_BUTTON_X) && session.isPlusMember && currentTab == TAB_GLOBAL_LOBBY) {
                session.filterIndex = (session.filterIndex + 1) % 4;
                needsRedraw = true;
            }
            if ((vpad.trigger & VPAD_BUTTON_Y) && currentTab == TAB_JUNETOON_PLUS) {
                session.isPlusMember = !session.isPlusMember;
                if (!session.isPlusMember) session.filterIndex = 0;
                needsRedraw = true;
            }
        }

        if (needsRedraw) {
            DrawScreen(currentTab, session);
            needsRedraw = false;
        }

        OSSleepTicks(OSMillisecondsToTicks(16));
    }

    if (camHandle >= 0) {
        CAMClose(camHandle);
        CAMExit(camHandle);
    }
    nn::fp::Finalize();
    WHBLogConsoleShutdown();
    WHBProcShutdown();
    return 0;
}
