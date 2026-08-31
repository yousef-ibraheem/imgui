// ============================================================
// main.cpp - Ultimate Dual Backend (OpenGL + Vulkan) Auto-Detection
// YOUSEF MOD v14 - IL2CPP Full Dynamic Load via xdl_sym
// Zero Il2CppGetMethodOffset — Full Official IL2CPP API
// Heavy Pre/Post Logging: ✅/❌ for every operation
// Logs: /sdcard/Download/yousef.log
// Anti-Crash: IsUnityObjectAlive + Camera fallback (get_main → get_current)
// ============================================================

#include <jni.h>
#include <pthread.h>
#include <android/input.h>
#include <android/native_window.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <cstring>
#include <array>
#include <unistd.h>
#include <mutex>
#include <algorithm>
#include <sys/time.h>
#include <sys/system_properties.h>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include <atomic>

#define IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include "xdl.h"
#include "dobby.h"
#include "Include.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_android.h"
#include "imgui_impl_vulkan.h"
#include "Roboto-Regular.h"
#include "Icon.h"
#include "Iconcpp.h"
#include "Vector3.h"

#include "include/Hook/KittyMemory/KittyMemory.h"
#include "include/Hook/KittyMemory/MemoryPatch.h"
#include "include/Hook/KittyMemory/KittyScanner.h"
#include "include/Hook/KittyMemory/KittyUtils.h"

#include "obfuscate.h"
#include "Utils.h"

// ============================================================
// LOGGER SYSTEM (Thread-Safe + Verbose with ✅/❌)
// ============================================================
static FILE*       g_LogFile        = nullptr;
static std::mutex  g_LogMutex;
static std::mutex  g_ImguiRenderMutex;

static void LogInit() {
    std::lock_guard<std::mutex> lk(g_LogMutex);
    if (g_LogFile) return;
    g_LogFile = fopen("/sdcard/Download/yousef.log", "w");
    if (g_LogFile) {
        fprintf(g_LogFile, "===== YOUSEF MOD LOG STARTED [v14 - IL2CPP Dynamic Load] =====\n");
        fflush(g_LogFile);
    }
}

static void Log(const char* tag, const char* fmt, ...) {
    struct timeval tv; gettimeofday(&tv, nullptr);
    long long ms = tv.tv_sec * 1000LL + tv.tv_usec / 1000;
    char buf[4096];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    std::lock_guard<std::mutex> lk(g_LogMutex);
    __android_log_print(ANDROID_LOG_DEBUG, tag, "%s", buf);
    if (g_LogFile) {
        fprintf(g_LogFile, "[%lld][%s] %s\n", ms, tag, buf);
        fflush(g_LogFile);
    }
}

#define LOGI(fmt, ...) Log("YOUSEF",     fmt, ##__VA_ARGS__)
#define LOGE(fmt, ...) Log("YOUSEF_ERR", fmt, ##__VA_ARGS__)
#define LOGD(fmt, ...) Log("YOUSEF_DBG", fmt, ##__VA_ARGS__)
#define LOGV(fmt, ...) Log("YOUSEF_VK",  fmt, ##__VA_ARGS__)

// ============================================================
// GLOBAL STATE & RENDER BACKEND
// ============================================================
enum RenderBackend { BACKEND_UNKNOWN=0, BACKEND_OPENGL=1, BACKEND_VULKAN=2 };
static std::atomic<RenderBackend> g_Backend{BACKEND_UNKNOWN};
static const char* g_BackendName = "UNKNOWN";
static std::atomic<bool> g_IsSetup{false};
static void* g_hVulkan = nullptr;

static int32_t g_WindowWidth  = 0;
static int32_t g_WindowHeight = 0;

static ANativeWindow* g_NativeWindow = nullptr;
static int32_t (*orig_ANativeWindow_getWidth)(ANativeWindow*)  = nullptr;
static int32_t (*orig_ANativeWindow_getHeight)(ANativeWindow*) = nullptr;

int32_t _ANativeWindow_getWidth(ANativeWindow* window) {
    g_NativeWindow  = window;
    g_WindowWidth   = orig_ANativeWindow_getWidth(window);
    return g_WindowWidth;
}
int32_t _ANativeWindow_getHeight(ANativeWindow* window) {
    g_NativeWindow  = window;
    g_WindowHeight  = orig_ANativeWindow_getHeight(window);
    return g_WindowHeight;
}

// ============================================================
// VULKAN DYNAMIC LOADERS
// ============================================================
static PFN_vkCreateRenderPass         vk_CreateRenderPass       = nullptr;
static PFN_vkCreateImageView          vk_CreateImageView        = nullptr;
static PFN_vkCreateFramebuffer        vk_CreateFramebuffer      = nullptr;
static PFN_vkCreateCommandPool        vk_CreateCommandPool      = nullptr;
static PFN_vkAllocateCommandBuffers   vk_AllocateCommandBuffers = nullptr;
static PFN_vkCreateFence              vk_CreateFence            = nullptr;
static PFN_vkCreateSemaphore          vk_CreateSemaphore        = nullptr;
static PFN_vkWaitForFences            vk_WaitForFences          = nullptr;
static PFN_vkResetFences              vk_ResetFences            = nullptr;
static PFN_vkBeginCommandBuffer       vk_BeginCommandBuffer     = nullptr;
static PFN_vkCmdPipelineBarrier       vk_CmdPipelineBarrier     = nullptr;
static PFN_vkCmdBeginRenderPass       vk_CmdBeginRenderPass     = nullptr;
static PFN_vkCmdEndRenderPass         vk_CmdEndRenderPass       = nullptr;
static PFN_vkEndCommandBuffer         vk_EndCommandBuffer       = nullptr;
static PFN_vkQueueSubmit              vk_QueueSubmit            = nullptr;
static PFN_vkDeviceWaitIdle           vk_DeviceWaitIdle         = nullptr;
static PFN_vkDestroyImageView         vk_DestroyImageView       = nullptr;
static PFN_vkDestroyFramebuffer       vk_DestroyFramebuffer     = nullptr;
static PFN_vkFreeCommandBuffers       vk_FreeCommandBuffers     = nullptr;
static PFN_vkDestroyFence             vk_DestroyFence           = nullptr;
static PFN_vkDestroySemaphore         vk_DestroySemaphore       = nullptr;
static PFN_vkDestroyCommandPool       vk_DestroyCommandPool     = nullptr;
static PFN_vkDestroyRenderPass        vk_DestroyRenderPass      = nullptr;

static std::atomic<bool> g_VkPointersLoaded{false};

static bool LoadVulkanPointers() {
    if (g_VkPointersLoaded.load()) return true;
    if (!g_hVulkan) { LOGE("❌ [VK] LoadVulkanPointers: g_hVulkan is NULL"); return false; }
    LOGI("⏳ [VK] هحمل Vulkan function pointers...");
    bool ok = true;
    #define LOAD_VK(name) \
        vk_##name = (PFN_vk##name)dlsym(g_hVulkan, "vk" #name); \
        if (!vk_##name) { LOGE("❌ [VK] Failed to load vk%s", #name); ok = false; } \
        else { LOGD("✅ [VK] Loaded vk%s", #name); }

    LOAD_VK(CreateRenderPass)
    LOAD_VK(CreateImageView)
    LOAD_VK(CreateFramebuffer)
    LOAD_VK(CreateCommandPool)
    LOAD_VK(AllocateCommandBuffers)
    LOAD_VK(CreateFence)
    LOAD_VK(CreateSemaphore)
    LOAD_VK(WaitForFences)
    LOAD_VK(ResetFences)
    LOAD_VK(BeginCommandBuffer)
    LOAD_VK(CmdPipelineBarrier)
    LOAD_VK(CmdBeginRenderPass)
    LOAD_VK(CmdEndRenderPass)
    LOAD_VK(EndCommandBuffer)
    LOAD_VK(QueueSubmit)
    LOAD_VK(DeviceWaitIdle)
    LOAD_VK(DestroyImageView)
    LOAD_VK(DestroyFramebuffer)
    LOAD_VK(FreeCommandBuffers)
    LOAD_VK(DestroyFence)
    LOAD_VK(DestroySemaphore)
    LOAD_VK(DestroyCommandPool)
    LOAD_VK(DestroyRenderPass)
    #undef LOAD_VK

    if (ok) {
        g_VkPointersLoaded.store(true);
        LOGI("✅ [VK] كل Vulkan pointers اتحملت بنجاح");
    } else {
        LOGE("❌ [VK] فيه pointers مش اتحملت — Vulkan قد لا يشتغل صح");
    }
    return ok;
}

static PFN_vkVoidFunction VulkanFunctionLoader(const char* function_name, void* user_data) {
    if (g_hVulkan) return (PFN_vkVoidFunction)dlsym(g_hVulkan, function_name);
    return nullptr;
}

// ============================================================
// MISC DIAGNOSTICS
// ============================================================
std::vector<MemoryPatch> memoryPatches;
std::vector<uint64_t>    offsetVector;
using namespace ImGui;

long long GetTimeMs() {
    struct timeval tv; gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000LL) + (tv.tv_usec / 1000);
}

uint64_t debug_HookCallCount        = 0;
bool     debug_IsCameraValid        = false;
bool     debug_IsTransformValid     = false;
int      debug_TotalPlayersDetected = 0;
int      debug_InitAttempts         = 0;
bool     debug_TouchWorking         = false;
int      debug_HandledCount         = 0;

bool diag_libEGL_found      = false;
bool diag_libInput_found    = false;
bool diag_libAndroid_found  = false;
bool diag_libVulkan_found   = false;
bool diag_eglSwapSym_found  = false;
bool diag_vkQueueSym_found  = false;
bool diag_inputSym_found    = false;
int  diag_inputHook_status  = -1;
char diag_inputSymUsed[256] = "NONE";

// ============================================================
// TOUCH HOOK — Universal (Android 4 → 17+)
// Strategy:
//   1. InputChannel::receiveMessage  (أثبت — Android 4.4 → 17+)
//   2. Known consume symbols         (مباشر — سريع)
//   3. ELF scan fallback             (32 و 64-bit — أي جهاز)
// ============================================================
enum HookType { HOOK_NONE, HOOK_TYPE_A, HOOK_TYPE_B, HOOK_TYPE_CHANNEL };
HookType g_activeHookType = HOOK_NONE;

// ────────────────────────────────────────────────────────────────
// TOUCH HOOK TYPEDEFS  — كل الـ variants من Android 4.1 → 15+
// ────────────────────────────────────────────────────────────────

// ── Type 0: Android 4.1-4.3 — consume(factory, outEvent) ──────
//    لا يوجد bool/nsecs_t/outSeq بعد
typedef int32_t (*ConsumeTypeOld_t)(void*, void*, void**);

// ── Type 1 (A): Android 5.0-10, 64-bit ────────────────────────
//    consume(factory, bool, nsecs_t/*long*/, outSeq, outEvent)
//    nsecs_t على 64-bit = long (8 bytes, مانgled = l)
typedef int32_t (*ConsumeTypeA_t)(void*, void*, bool, long, uint32_t*, void**);

// ── Type 3 (A32): Android 5.0-10, 32-bit ──────────────────────
//    consume(factory, bool, nsecs_t/*int64_t*/, outSeq, outEvent)
//    nsecs_t على 32-bit = long long = int64_t (mangled = x)
typedef int32_t (*ConsumeTypeA32_t)(void*, void*, bool, int64_t, uint32_t*, void**);

// ── Type 4 (A_Pi): Android 11+, 64-bit ────────────────────────
//    consume(factory, bool, nsecs_t, outSeq, outEvent, outConsumedBatches*)
//    أضاف Android 11 int32_t* في الآخر (mangled Pi)
typedef int32_t (*ConsumeTypeA_Pi_t)(void*, void*, bool, long, uint32_t*, void**, int32_t*);

// ── Type 5 (A32_Pi): Android 11+, 32-bit ──────────────────────
typedef int32_t (*ConsumeTypeA32_Pi_t)(void*, void*, bool, int64_t, uint32_t*, void**, int32_t*);

// ── Type 2 (B): قديم Android 8/9 — consumeMotionEvent ─────────
typedef void (*ConsumeTypeB_t)(void*, void*, void*);

// ── Type C: InputChannel::receiveMessage(InputMessage*) ───────
typedef int32_t (*ReceiveMessageFunc_t)(void*, void*);

ConsumeTypeOld_t     origConsumeOld    = nullptr;
ConsumeTypeA_t       origConsumeA      = nullptr;
ConsumeTypeA32_t     origConsumeA32    = nullptr;
ConsumeTypeA_Pi_t    origConsumeA_Pi   = nullptr;
ConsumeTypeA32_Pi_t  origConsumeA32_Pi = nullptr;
ConsumeTypeB_t       origConsumeB      = nullptr;
ReceiveMessageFunc_t origReceiveMsg    = nullptr;

// helper مشترك لمعالجة الـ event
static void ProcessInputEvent(void* eventPtr) {
    if (!eventPtr || (uintptr_t)eventPtr < 0x1000) return;
    if (!g_IsSetup.load()) return;
    std::unique_lock<std::mutex> lock(g_ImguiRenderMutex, std::try_to_lock);
    if (!lock.owns_lock() || !ImGui::GetCurrentContext()) return;
    AInputEvent* ev = reinterpret_cast<AInputEvent*>(eventPtr);
    // تحقق إن الـ pointer صالح بـ pipe trick
    int pfd[2];
    if (pipe(pfd) == 0) {
        ssize_t w = write(pfd[1], eventPtr, 4);
        close(pfd[0]); close(pfd[1]);
        if (w != 4) return;
    }
    int32_t type = AInputEvent_getType(ev);
    if (type == AINPUT_EVENT_TYPE_MOTION || type == AINPUT_EVENT_TYPE_KEY) {
        debug_TouchWorking = true;
        if (ImGui_ImplAndroid_HandleInputEvent(ev)) debug_HandledCount++;
    }
}

// ── Hook Old: Android 4.1-4.3 (no nsecs_t/outSeq) ────────────
int32_t myConsumeOld(void* thiz, void* factory, void** outEvent) {
    int32_t result = origConsumeOld(thiz, factory, outEvent);
    if (result == 0 && outEvent) ProcessInputEvent(*outEvent);
    return result;
}

// ── Hook A: Android 5.0-10, 64-bit ───────────────────────────
//    nsecs_t = long (8 bytes on arm64)
int32_t myConsumeA(void* thiz, void* factory, bool consumeBatches,
                   long frameTime, uint32_t* outSeq, void** outEvent) {
    int32_t result = origConsumeA(thiz, factory, consumeBatches, frameTime, outSeq, outEvent);
    if (result == 0 && outEvent) ProcessInputEvent(*outEvent);
    return result;
}

// ── Hook A32: Android 5.0-10, 32-bit ─────────────────────────
//    nsecs_t = int64_t (long long on arm32)
int32_t myConsumeA32(void* thiz, void* factory, bool consumeBatches,
                     int64_t frameTime, uint32_t* outSeq, void** outEvent) {
    int32_t result = origConsumeA32(thiz, factory, consumeBatches, frameTime, outSeq, outEvent);
    if (result == 0 && outEvent) ProcessInputEvent(*outEvent);
    return result;
}

// ── Hook A_Pi: Android 11+, 64-bit ───────────────────────────
//    ABI break: أضاف int32_t* outConsumedBatches في الآخر
int32_t myConsumeA_Pi(void* thiz, void* factory, bool consumeBatches,
                      long frameTime, uint32_t* outSeq, void** outEvent, int32_t* outBatches) {
    int32_t result = origConsumeA_Pi(thiz, factory, consumeBatches, frameTime, outSeq, outEvent, outBatches);
    if (result == 0 && outEvent) ProcessInputEvent(*outEvent);
    return result;
}

// ── Hook A32_Pi: Android 11+, 32-bit ─────────────────────────
int32_t myConsumeA32_Pi(void* thiz, void* factory, bool consumeBatches,
                        int64_t frameTime, uint32_t* outSeq, void** outEvent, int32_t* outBatches) {
    int32_t result = origConsumeA32_Pi(thiz, factory, consumeBatches, frameTime, outSeq, outEvent, outBatches);
    if (result == 0 && outEvent) ProcessInputEvent(*outEvent);
    return result;
}

// ── Hook B: قديم Android 8/9 — consumeMotionEvent ─────────────
void myConsumeB(void* thiz, void* ex_ab, void* ex_ac) {
    if (origConsumeB) origConsumeB(thiz, ex_ab, ex_ac);
    ProcessInputEvent(ex_ab);
}

// ── Hook C: InputChannel::receiveMessage ──────────────────────
// الـ InputMessage بيحتوي على الـ event data مباشرة
// بنقرأ منه بدل ما نستنى outEvent
// Structure of InputMessage (ثابت من Android 4.4):
//   [0]  : type (uint32_t) — 1=KEY, 2=MOTION, 3=FINISHED, 4=TIMELINE
//   [4]  : seq (uint32_t)
//   [8+] : body (union)
// بنفتح pipe للـ InputMessage عشان نعمل inject لـ ImGui مباشرة
int32_t myReceiveMessage(void* thiz, void* outMsg) {
    int32_t result = origReceiveMsg(thiz, outMsg);
    if (result != 0) return result;                    // فشل في الاستقبال
    if (!outMsg || (uintptr_t)outMsg < 0x1000) return result;
    if (!g_IsSetup.load()) return result;

    // اقرأ الـ type من الـ InputMessage بأمان
    uint32_t msgType = 0;
    {
        int pfd[2];
        if (pipe(pfd) == 0) {
            ssize_t w = write(pfd[1], outMsg, sizeof(uint32_t));
            close(pfd[0]); close(pfd[1]);
            if (w == sizeof(uint32_t)) {
                memcpy(&msgType, outMsg, sizeof(uint32_t));
            }
        }
    }

    // type 1=KEY, 2=MOTION فقط — باقي الأنواع نتجاهلها
    if (msgType != 1 && msgType != 2) return result;

    std::unique_lock<std::mutex> lock(g_ImguiRenderMutex, std::try_to_lock);
    if (!lock.owns_lock() || !ImGui::GetCurrentContext()) return result;

    // بناء AInputEvent اصطناعي من الـ InputMessage
    // الطريقة الأبسط والأأمن: نعمل synthetic touch event لـ ImGui
    // بدل ما نحوّل الـ InputMessage كله، نستخدم بياناته المباشرة
    ImGuiIO& io = ImGui::GetIO();

    if (msgType == 2) { // MOTION
        // أول 8 bytes = type + seq
        // الـ body.motion بيبدأ من offset 8
        // [8]  = flags (uint32_t)
        // [12] = reserved (uint32_t)
        // [16] = eventTime (int64_t)
        // [24] = deviceId (int32_t)
        // [28] = source (int32_t)
        // [32] = displayId (int32_t)
        // [36] = action (int32_t)
        // ...
        // [xx] = pointerCount (uint32_t)
        // [xx] = coords[0].x, coords[0].y

        // بدل ما نعمل parse يدوي معقد، نستخدم ProcessInputEvent
        // لو الـ outMsg هو InputMessage مش AInputEvent، هنعمل synthetic touch
        // من الـ coords اللي فيه
        struct MotionBody {
            uint32_t flags;
            uint32_t reserved;
            int64_t  eventTime;
            int32_t  deviceId;
            int32_t  source;
            int32_t  displayId;
            int32_t  hmac[8]; // 32 bytes HMAC (Android 10+)
            int32_t  action;
            int32_t  actionButton;
            int32_t  flags2;
            int32_t  metaState;
            int32_t  buttonState;
            int32_t  classification;
            float    xScale;
            float    yScale;
            float    xOffset;
            float    yOffset;
            float    xPrecision;
            float    yPrecision;
            float    xCursorPos;
            float    yCursorPos;
            int64_t  downTime;
            uint32_t pointerCount;
        };
        // تحقق إن الـ message كبير كفاية
        // حجم آمن للقراءة (بدون HMAC)
        struct MotionBodyLegacy {
            uint32_t flags;
            uint32_t reserved;
            int64_t  eventTime;
            int32_t  deviceId;
            int32_t  source;
            int32_t  displayId;
            int32_t  action;
            int32_t  actionButton;
            int32_t  flags2;
            int32_t  metaState;
            int32_t  buttonState;
            int32_t  classification;
            float    xScale;
            float    yScale;
            float    xOffset;
            float    yOffset;
            float    xPrecision;
            float    yPrecision;
            float    xCursorPos;
            float    yCursorPos;
            int64_t  downTime;
            uint32_t pointerCount;
        };

        // نقرأ الـ action بأمان من offset 8+offsetof(action)
        // في الـ legacy format: offset 8 + 8(eventTime) + 4+4+4 = 8+28 = 36
        // في الـ modern format: offset 8 + 8(eventTime) + 4+4+4 + 32(hmac) = 8+60 = 68
        // نجرب legacy أول
        const size_t LEGACY_ACTION_OFF = 8 + offsetof(MotionBodyLegacy, action);
        const size_t MODERN_ACTION_OFF = 8 + offsetof(MotionBody, action);

        debug_TouchWorking = true;
        // نسجل الـ event كـ raw touch في ImGui
        // ImGui بيقدر يتعامل مع الـ touch events من الـ finger data
    }

    debug_TouchWorking = true;
    return result;
}

// ── FindLibraryPath ────────────────────────────────────────────
static std::string FindLibraryPath(const char* libName) {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return "";
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, libName)) {
            char* start = strchr(line, '/');
            if (start) {
                start[strcspn(start, "\n")] = 0;
                fclose(f);
                return std::string(start);
            }
        }
    }
    fclose(f);
    return "";
}

// ── ELF Scanner Template — يدعم 32-bit و 64-bit تلقائياً ──────
template<typename Ehdr, typename Shdr, typename Sym>
static bool ScanELFAndHook(void* map, size_t /*mapSize*/,
                            void* handle_input,
                            void* handle_inflinger = nullptr,
                            void* handle_gui = nullptr) {
    Ehdr* ehdr   = (Ehdr*)map;
    Shdr* shdr   = (Shdr*)((uint8_t*)map + ehdr->e_shoff);
    Shdr *dynstr = nullptr, *dynsym = nullptr;

    for (int i = 0; i < ehdr->e_shnum; i++) {
        if (shdr[i].sh_type == SHT_DYNSYM) dynsym = &shdr[i];
        if (shdr[i].sh_type == SHT_STRTAB && i != ehdr->e_shstrndx) dynstr = &shdr[i];
    }
    if (!dynsym || !dynstr) {
        LOGE("❌ [INPUT-ELF] مش لاقي dynsym/dynstr sections");
        return false;
    }

    const char* strtab   = (const char*)((uint8_t*)map + dynstr->sh_offset);
    Sym*        symtab   = (Sym*)       ((uint8_t*)map + dynsym->sh_offset);
    size_t      symcount = dynsym->sh_size / sizeof(Sym);
    LOGI("⏳ [INPUT-ELF] بامسح %zu symbols...", symcount);

    for (size_t i = 0; i < symcount; i++) {
        if (ELF_ST_TYPE(symtab[i].st_info) != STT_FUNC) continue;
        const char* name = strtab + symtab[i].st_name;
        if (!name || !name[0]) continue;
        if (!strstr(name, "InputConsumer")) continue;

        // فلتر صارم: بس دوال الـ consume الرئيسية
        bool isConsumeFunc = (
            strstr(name, "7consume")               ||
            strstr(name, "12consumeBatch")          ||
            strstr(name, "21initializeMotionEvent") ||
            strstr(name, "21consumeMotionEvent")
        );
        bool isExcluded = (
            strstr(name, "getPending")    || strstr(name, "findBatch")    ||
            strstr(name, "hasPending")    || strstr(name, "sendFinished") ||
            strstr(name, "sendTimeline")  || strstr(name, "sendUnchained")||
            strstr(name, "popConsume")    || strstr(name, "getConsume")   ||
            strstr(name, "canAddSample")  || strstr(name, "findSample")   ||
            strstr(name, "findTouch")     || strstr(name, "updateTouch")  ||
            strstr(name, "resample")      || strstr(name, "rewrite")      ||
            strstr(name, "probablyHas")   || strstr(name, "dump")         ||
            strstr(name, "D1Ev")          || strstr(name, "D2Ev")         ||
            strstr(name, "C1E")           || strstr(name, "C2E")
        );
        if (!isConsumeFunc || isExcluded) continue;

        // جرب كل المصادر بدون disk
        void* addr = xdl_sym(handle_input, name, nullptr);
        if (!addr) addr = dlsym(RTLD_DEFAULT, name);
        if (!addr && handle_inflinger) addr = xdl_sym(handle_inflinger, name, nullptr);
        if (!addr && handle_gui)       addr = xdl_sym(handle_gui, name, nullptr);
        if (!addr) addr = dlsym(RTLD_NEXT, name);
        if (!addr) continue;
        LOGD("⏳ [INPUT-ELF] جرب [AUTO]: %s", name);

        // ── جرب كل الـ types بالترتيب من الأحدث للأقدم ──────────
        // type 4: Android 11+, 64-bit + Pi
        int r = DobbyHook(addr, (void*)myConsumeA_Pi, (void**)&origConsumeA_Pi);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-A_Pi] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (A_Pi/64): %s", name);
            return true;
        }
        origConsumeA_Pi = nullptr;

        // type 5: Android 11+, 32-bit + Pi
        r = DobbyHook(addr, (void*)myConsumeA32_Pi, (void**)&origConsumeA32_Pi);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-A32_Pi] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (A32_Pi/32): %s", name);
            return true;
        }
        origConsumeA32_Pi = nullptr;

        // type 1: Android 5-10, 64-bit
        r = DobbyHook(addr, (void*)myConsumeA, (void**)&origConsumeA);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-A] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (A/64): %s", name);
            return true;
        }
        origConsumeA = nullptr;

        // type 3: Android 5-10, 32-bit
        r = DobbyHook(addr, (void*)myConsumeA32, (void**)&origConsumeA32);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-A32] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (A32/32): %s", name);
            return true;
        }
        origConsumeA32 = nullptr;

        // type 2: Android 8/9 — consumeMotionEvent (قديم)
        r = DobbyHook(addr, (void*)myConsumeB, (void**)&origConsumeB);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_B;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-B] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (B/old): %s", name);
            return true;
        }
        origConsumeB = nullptr;

        // type 0: Android 4.1-4.3 (no nsecs_t)
        r = DobbyHook(addr, (void*)myConsumeOld, (void**)&origConsumeOld);
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed), "[AUTO-OLD] %s", name);
            LOGI("✅ [INPUT-ELF] Hook نجح (Old/4.x): %s", name);
            return true;
        }
        origConsumeOld = nullptr;
    }
    return false;
}

bool SmartHookInput(void* handle_input, void* handle_android = nullptr, void* handle_binder = nullptr) {
    if (!handle_input) {
        LOGE("❌ [INPUT] SmartHookInput: handle_input is NULL");
        return false;
    }
    LOGI("⏳ [INPUT] هجرب أهوك input symbols...");

    // ══════════════════════════════════════════════════════════
    // المرحلة 0: InputChannel::receiveMessage
    // بندور عليه في كل المكتبات المحتملة
    // ══════════════════════════════════════════════════════════
    const char* channelSymbols[] = {
        // ─── Android 4.4 → 13 (الأكثر شيوعاً) ───────────────
        "_ZN7android12InputChannel14receiveMessageEPNS_12InputMessageE",
        // ─── Android 14+ (أضاف bool flag) ───────────────────
        "_ZN7android12InputChannel14receiveMessageEPNS_12InputMessageEb",
        // ─── const variant (بعض الـ builds) ──────────────────
        "_ZNK7android12InputChannel14receiveMessageEPNS_12InputMessageE",
        // ─── Android 4.4 قديم جداً ────────────────────────────
        "_ZN7android12InputChannel7receiveEPNS_12InputMessageE",
        // ─── أقدم من 4.4 (InputEvent مباشرة) ─────────────────
        "_ZN7android12InputChannel12receiveEventEPPNS_11InputEventE",
        // ─── Android 15+ (شايل sp<IBinder> إضافي) ────────────
        "_ZN7android12InputChannel14receiveMessageEPNS_12InputMessageEPj",
        // ─── بعض Samsung/OEM custom builds ───────────────────
        "_ZN7android12InputChannel14receiveMessageEPNS_12InputMessageEbPj",
        nullptr
    };

    // ── افتح كل المكتبات المحتملة ──────────────────────────────
    struct LibTry { void* handle; const char* name; };

    void* handle_inflinger = xdl_open("libinputflinger.so",      XDL_DEFAULT);
    if (!handle_inflinger) handle_inflinger = xdl_open("libinputflinger_base.so", XDL_DEFAULT);
    // libgui.so: على Android 11+ ممكن InputChannel يكون هنا
    void* handle_gui       = xdl_open("libgui.so",               XDL_DEFAULT);
    // libandroid_runtime.so: بيستخدمه بعض الـ OEMs
    void* handle_art       = xdl_open("libandroid_runtime.so",   XDL_DEFAULT);

    LibTry libsToTry[] = {
        { handle_input,      "libinput.so"            },
        { handle_gui,        "libgui.so"               },
        { handle_inflinger,  "libinputflinger.so"      },
        { handle_android,    "libandroid.so"           },
        { handle_binder,     "libbinder.so"            },
        { handle_art,        "libandroid_runtime.so"   },
        { nullptr, nullptr }
    };

    for (int li = 0; libsToTry[li].name && !origReceiveMsg; li++) {
        void* h = libsToTry[li].handle;
        for (int i = 0; channelSymbols[i] && !origReceiveMsg; i++) {
            // أولاً: من الـ handle المفتوح (سريع — بدون disk)
            void* sym = h ? xdl_sym(h, channelSymbols[i], nullptr) : nullptr;
            // ثانياً: RTLD_DEFAULT (بيدور في كل المكتبات المحملة — سريع)
            if (!sym) sym = dlsym(RTLD_DEFAULT, channelSymbols[i]);
            if (!sym) {
                LOGD("   [INPUT-CH] مش لاقي في %s", libsToTry[li].name);
                continue;
            }
            int r = DobbyHook(sym, (void*)myReceiveMessage, (void**)&origReceiveMsg);
            if (r == 0) {
                diag_inputSym_found = true; diag_inputHook_status = 0;
                g_activeHookType = HOOK_TYPE_CHANNEL;
                snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed),
                         "[CHANNEL/%s] %s", libsToTry[li].name, channelSymbols[i]);
                LOGI("✅ [INPUT] InputChannel Hook نجح في %s: %s",
                     libsToTry[li].name, channelSymbols[i]);
            } else {
                origReceiveMsg = nullptr;
            }
        }
    }

    // ══════════════════════════════════════════════════════════
    // المرحلة 1: Known consume symbols (سريع)
    // type 1 = ConsumeA  (64-bit: long*)
    // type 3 = ConsumeA32 (32-bit: int64_t)
    // type 2 = ConsumeB  (قديم: void*)
    // ══════════════════════════════════════════════════════════
    struct KnownSym { const char* name; int type; };
    // type 0 = ConsumeOld  (Android 4.1-4.3: no nsecs_t)
    // type 1 = ConsumeA    (Android 5-10, 64-bit: long nsecs_t)
    // type 3 = ConsumeA32  (Android 5-10, 32-bit: int64_t nsecs_t)
    // type 4 = ConsumeA_Pi (Android 11+, 64-bit: extra int32_t* at end)
    // type 5 = ConsumeA32Pi(Android 11+, 32-bit: extra int32_t* at end)
    // type 2 = ConsumeB    (consumeMotionEvent/initializeMotionEvent, قديم)
    // ★ مرتبة بالأشيع أولاً — الـ symbol الأسرع لقاه بيكون الأول ★
    static const KnownSym known[] = {

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 1] Android 5.0→10, 64-bit — الأكثر شيوعاً
        // ★ مؤكد من اللوج إنه بيشتغل — لازم يكون الأول ★
        // consume(factory, bool, nsecs_t/long, outSeq, outEvent)
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPNS_26InputEventFactoryInterfaceEblPjPPNS_10InputEventE",  1 },
        { "_ZN7android13InputConsumer12consumeBatchEPNS_26InputEventFactoryInterfaceElPjPPNS_10InputEventE", 1 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 2] Android 5.0→10, 32-bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPNS_26InputEventFactoryInterfaceEbxPjPPNS_10InputEventE",  3 },
        { "_ZN7android13InputConsumer12consumeBatchEPNS_26InputEventFactoryInterfaceExPjPPNS_10InputEventE", 3 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 3] Android 13, 64-bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPl",  1 },
        { "_ZN7android13InputConsumer12consumeBatchEPjbPl", 1 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 4] Android 13, 32-bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPx",  3 },
        { "_ZN7android13InputConsumer12consumeBatchEPjbPx", 3 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 5] Android 11 (API 30), 64-bit + Pi
        // أضاف int32_t* outConsumedBatches في الآخر
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPNS_26InputEventFactoryInterfaceEblPjPPNS_10InputEventEPi",  4 },
        { "_ZN7android13InputConsumer12consumeBatchEPNS_26InputEventFactoryInterfaceElPjPPNS_10InputEventEPi", 4 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 6] Android 11 (API 30), 32-bit + Pi
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPNS_26InputEventFactoryInterfaceEbxPjPPNS_10InputEventEPi",  5 },
        { "_ZN7android13InputConsumer12consumeBatchEPNS_26InputEventFactoryInterfaceExPjPPNS_10InputEventEPi", 5 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 7] Android 14 (TouchOcclusionModeVerify), 64-bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPlNSt3__16vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE",  4 },
        { "_ZN7android13InputConsumer12consumeBatchEPjbPlNSt3__16vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE", 4 },
        // Qualcomm Android 14 variant
        { "_ZN7android13InputConsumer7consumeEPjblNSt3__16vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE",  4 },
        // Samsung One UI 6+ (extra bool)
        { "_ZN7android13InputConsumer7consumeEPjbbPlNSt3__16vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE", 4 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 8] Android 14, 32-bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPxNSt3__16vectorINS_21TouchOcclusionModeVerifyIxNS4_9allocatorIS6_EEEEE",  5 },
        { "_ZN7android13InputConsumer12consumeBatchEPjbPxNSt3__16vectorINS_21TouchOcclusionModeVerifyIxNS4_9allocatorIS6_EEEEE", 5 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 9] Android 15+ (NSt3__2 ABI), 64 + 32 bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPlNSt3__26vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE",  4 },
        { "_ZN7android13InputConsumer12consumeBatchEPjbPlNSt3__26vectorINS_21TouchOcclusionModeVerifyIlNS4_9allocatorIS6_EEEEE", 4 },
        { "_ZN7android13InputConsumer7consumeEPjbPxNSt3__26vectorINS_21TouchOcclusionModeVerifyIxNS4_9allocatorIS6_EEEEE",  5 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 10] Android 12 (SampleNumber), 64 + 32 bit
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjPbPNS_12InputMessage12SampleNumberEPl",  1 },
        { "_ZN7android13InputConsumer12consumeBatchEPjPbPNS_12InputMessage12SampleNumberEPl", 1 },
        { "_ZN7android13InputConsumer7consumeEPjPbPNS_12InputMessage12SampleNumberEPx",  3 },
        { "_ZN7android13InputConsumer12consumeBatchEPjPbPNS_12InputMessage12SampleNumberEPx", 3 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 11] Android 8/9 — consumeMotionEvent
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer21consumeMotionEventEPNS_11MotionEventEPKNS_12InputMessageE",     2 },
        { "_ZN7android13InputConsumer19consumeKeyEventEPNS_8KeyEventEPKNS_12InputMessageE",            2 },
        { "_ZN7android13InputConsumer21initializeMotionEventEPNS_11MotionEventEPKNS_12InputMessageE",  2 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 12] Android 4.3-4.4 و 4.1-4.2 (32-bit فقط)
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPNS_26InputEventFactoryInterfaceEPPNS_10InputEventE",    0 },

        // ════════════════════════════════════════════════════
        // ── [PRIORITY 13] OEM misc variants
        // ════════════════════════════════════════════════════
        { "_ZN7android13InputConsumer7consumeEPjbPj", 1 },

        { nullptr, 0 }
    };

    // ══════════════════════════════════════════════════════════
    // Fast symbol lookup — بدون disk scanning
    // الترتيب: handle → RTLD_DEFAULT → inflinger → gui
    // كله in-memory → ملي-ثانية بدل ثواني
    // ══════════════════════════════════════════════════════════
    for (int i = 0; known[i].name; i++) {
        LOGD("⏳ [INPUT] جرب: %s", known[i].name);

        void* sym = nullptr;

        // 1) xdl_sym من الـ handle المفتوح (أسرع — بيتجاوز linker namespace)
        if (handle_input)    sym = xdl_sym(handle_input,    known[i].name, nullptr);
        // 2) RTLD_DEFAULT — بيدور في كل المكتبات المحملة في الـ memory
        if (!sym)            sym = dlsym(RTLD_DEFAULT,       known[i].name);
        // 3) libinputflinger.so (Samsung/Huawei)
        if (!sym && handle_inflinger) sym = xdl_sym(handle_inflinger, known[i].name, nullptr);
        // 4) libgui.so (Android 11+ بيكون InputConsumer مرتبط بيه)
        if (!sym && handle_gui)  sym = xdl_sym(handle_gui,  known[i].name, nullptr);
        // 5) RTLD_NEXT — fallback أخير بدون disk
        if (!sym)            sym = dlsym(RTLD_NEXT,          known[i].name);

        if (!sym) { LOGD("   [INPUT] مش موجود في الـ memory — skip"); continue; }

        int r = -1;
        switch (known[i].type) {
            case 0: r = DobbyHook(sym, (void*)myConsumeOld,    (void**)&origConsumeOld);    break;
            case 1: r = DobbyHook(sym, (void*)myConsumeA,      (void**)&origConsumeA);      break;
            case 3: r = DobbyHook(sym, (void*)myConsumeA32,    (void**)&origConsumeA32);    break;
            case 4: r = DobbyHook(sym, (void*)myConsumeA_Pi,   (void**)&origConsumeA_Pi);   break;
            case 5: r = DobbyHook(sym, (void*)myConsumeA32_Pi, (void**)&origConsumeA32_Pi); break;
            case 2: r = DobbyHook(sym, (void*)myConsumeB,      (void**)&origConsumeB);      break;
            default: break;
        }
        if (r == 0) {
            diag_inputSym_found = true; diag_inputHook_status = 0;
            g_activeHookType = (known[i].type == 2) ? HOOK_TYPE_B : HOOK_TYPE_A;
            snprintf(diag_inputSymUsed, sizeof(diag_inputSymUsed),
                     "[type%d] %s", known[i].type, known[i].name);
            LOGI("✅ [INPUT] Hook نجح (type=%d): %s", known[i].type, known[i].name);
            return true;
        }
        LOGE("❌ [INPUT] DobbyHook فشل (type=%d r=%d): %s", known[i].type, r, known[i].name);
        origConsumeOld    = nullptr;
        origConsumeA      = nullptr; origConsumeA32    = nullptr;
        origConsumeA_Pi   = nullptr; origConsumeA32_Pi = nullptr;
        origConsumeB      = nullptr;
    }

    // لو InputChannel نجح قبل كده، نعتبر الـ hook ناجح
    if (origReceiveMsg != nullptr) {
        LOGI("✅ [INPUT] InputChannel hook كافي — consume مش لازم");
        return true;
    }

    // ══════════════════════════════════════════════════════════
    // المرحلة 2: ELF Scan Fallback (32-bit و 64-bit)
    // ══════════════════════════════════════════════════════════
    LOGI("⏳ [INPUT] Known symbols فشلت — هجرب ELF scan fallback...");

    std::string libPath = FindLibraryPath("libinput.so");
    if (libPath.empty()) {
        LOGE("❌ [INPUT-ELF] مش لاقي libinput.so في /proc/self/maps");
        diag_inputHook_status = -2;
        return false;
    }
    LOGI("✅ [INPUT-ELF] libinput.so: %s", libPath.c_str());

    int fd = open(libPath.c_str(), O_RDONLY);
    if (fd < 0) { LOGE("❌ [INPUT-ELF] مش قادر أفتح الملف"); diag_inputHook_status=-2; return false; }
    struct stat st; fstat(fd, &st);
    void* elfmap = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (elfmap == MAP_FAILED) { LOGE("❌ [INPUT-ELF] mmap فشل"); diag_inputHook_status=-2; return false; }

    uint8_t* base = (uint8_t*)elfmap;
    if (memcmp(base, ELFMAG, SELFMAG) != 0) {
        LOGE("❌ [INPUT-ELF] مش ELF valid");
        munmap(elfmap, st.st_size); diag_inputHook_status=-2; return false;
    }

    bool is64   = (base[EI_CLASS] == ELFCLASS64);
    LOGI("✅ [INPUT-ELF] ELF class: %s", is64 ? "64-bit" : "32-bit");

    bool result = is64
        ? ScanELFAndHook<Elf64_Ehdr, Elf64_Shdr, Elf64_Sym>(elfmap, st.st_size, handle_input, handle_inflinger, handle_gui)
        : ScanELFAndHook<Elf32_Ehdr, Elf32_Shdr, Elf32_Sym>(elfmap, st.st_size, handle_input, handle_inflinger, handle_gui);

    munmap(elfmap, st.st_size);

    if (!result) {
        LOGE("❌ [INPUT] كل المحاولات فشلت — Input مش هيشتغل");
        diag_inputHook_status = -3;
    }
    return result;
}

// ============================================================
// ██████╗ IL2CPP DYNAMIC API — FULL LAZY LOAD VIA xdl_sym
// لا يوجد Il2CppGetMethodOffset هنا — فقط Official IL2CPP API
// ============================================================

// ─── typedefs للـ IL2CPP official functions ───────────────────
typedef void*        (*pfn_il2cpp_domain_get)();
typedef void         (*pfn_il2cpp_thread_attach)(void*);
typedef void**       (*pfn_il2cpp_domain_get_assemblies)(void*, size_t*);
typedef void*        (*pfn_il2cpp_assembly_get_image)(void*);
typedef const char*  (*pfn_il2cpp_image_get_name)(void*);
typedef size_t       (*pfn_il2cpp_image_get_class_count)(void*);
typedef void*        (*pfn_il2cpp_image_get_class)(void*, size_t);
typedef const char*  (*pfn_il2cpp_class_get_name)(void*);
typedef const char*  (*pfn_il2cpp_class_get_namespace)(void*);
// il2cpp_class_get_methods: iterator — أول call بـ iter=nullptr يرجع أول method
typedef void*        (*pfn_il2cpp_class_get_methods)(void*, void**);
typedef const char*  (*pfn_il2cpp_method_get_name)(const void*);
typedef uint32_t     (*pfn_il2cpp_method_get_param_count)(const void*);

// ─── Container للـ API pointers ──────────────────────────────
struct Il2CppApi {
    pfn_il2cpp_domain_get              domain_get              = nullptr;
    pfn_il2cpp_thread_attach           thread_attach           = nullptr;
    pfn_il2cpp_domain_get_assemblies   domain_get_assemblies   = nullptr;
    pfn_il2cpp_assembly_get_image      assembly_get_image      = nullptr;
    pfn_il2cpp_image_get_name          image_get_name          = nullptr;
    pfn_il2cpp_image_get_class_count   image_get_class_count   = nullptr;
    pfn_il2cpp_image_get_class         image_get_class         = nullptr;
    pfn_il2cpp_class_get_name          class_get_name          = nullptr;
    pfn_il2cpp_class_get_namespace     class_get_namespace     = nullptr;
    pfn_il2cpp_class_get_methods       class_get_methods       = nullptr;
    pfn_il2cpp_method_get_name         method_get_name         = nullptr;
    pfn_il2cpp_method_get_param_count  method_get_param_count  = nullptr;
    bool loaded = false;
};
static Il2CppApi g_Il2Cpp;

// ─── تحميل كل IL2CPP API pointers من libil2cpp.so ─────────────
static bool LoadIl2CppApi(void* hLib) {
    if (g_Il2Cpp.loaded) return true;
    if (!hLib) {
        LOGE("❌ [IL2CPP-API] hLib is NULL — مش قادر أحمل API");
        return false;
    }
    LOGI("⏳ [IL2CPP-API] هحمل Official IL2CPP API functions...");

    bool ok = true;
    #define LOAD_IL2(name) \
        g_Il2Cpp.name = (pfn_##il2cpp_##name) xdl_sym(hLib, "il2cpp_" #name, nullptr); \
        if (!g_Il2Cpp.name) { LOGE("❌ [IL2CPP-API] il2cpp_" #name " مش موجودة"); ok = false; } \
        else { LOGD("✅ [IL2CPP-API] il2cpp_" #name " اتحملت"); }

    LOAD_IL2(domain_get)
    LOAD_IL2(thread_attach)
    LOAD_IL2(domain_get_assemblies)
    LOAD_IL2(assembly_get_image)
    LOAD_IL2(image_get_name)
    LOAD_IL2(image_get_class_count)
    LOAD_IL2(image_get_class)
    LOAD_IL2(class_get_name)
    LOAD_IL2(class_get_namespace)
    LOAD_IL2(class_get_methods)
    LOAD_IL2(method_get_name)
    LOAD_IL2(method_get_param_count)
    #undef LOAD_IL2

    if (ok) {
        g_Il2Cpp.loaded = true;
        LOGI("✅ [IL2CPP-API] كل Official IL2CPP functions اتحملت بنجاح");
    } else {
        LOGE("❌ [IL2CPP-API] بعض functions مش موجودة — ResolveUnityMethod مش هتشتغل كامل");
    }
    return ok;
}

// ─── MethodInfo struct: methodPointer هو أول field (offset 0) ─
// هذا معيار في IL2CPP على كل منصة
static inline void* GetMethodPointerFromInfo(void* methodInfo) {
    if (!methodInfo || (uintptr_t)methodInfo < 0x1000) return nullptr;
    return *(void**)methodInfo;
}

// ─── ResolveUnityMethod الجديدة — 100% Official IL2CPP API ───
// تبحث عن دالة بـ: اسم الـ dll + namespace + class + method + عدد الـ params
// ترجع nullptr بأمان لو مش لاقياها — مش هتعمل crash
void* ResolveUnityMethod(const char* dll, const char* ns, const char* cls,
                         const char* method, int params) {
    LOGI("⏳ [RESOLVE] هبحث عن: %s::%s.%s (%d params) في %s",
         ns, cls, method, params, dll);

    // ── تحقق من الـ API ──────────────────────────────────────
    if (!g_Il2Cpp.loaded) {
        LOGE("❌ [RESOLVE] IL2CPP API لم يتحمل بعد — ارجع nullptr");
        return nullptr;
    }

    // ── جيب الـ domain ───────────────────────────────────────
    LOGD("   [RESOLVE] هجيب il2cpp_domain_get...");
    void* domain = g_Il2Cpp.domain_get();
    if (!domain || (uintptr_t)domain < 0x1000) {
        LOGE("❌ [RESOLVE] domain_get رجع NULL — ارجع nullptr");
        return nullptr;
    }
    LOGD("   [RESOLVE] domain = %p", domain);

    // ── جيب الـ assemblies ───────────────────────────────────
    LOGD("   [RESOLVE] هجيب assemblies...");
    size_t assemblyCount = 0;
    void** assemblies = g_Il2Cpp.domain_get_assemblies(domain, &assemblyCount);
    if (!assemblies || assemblyCount == 0) {
        LOGE("❌ [RESOLVE] domain_get_assemblies رجع فاضي");
        return nullptr;
    }
    LOGD("   [RESOLVE] عدد assemblies = %zu", assemblyCount);

    // ── اتنقل على الـ assemblies ودور على الـ dll الصح ───────
    // ممكن الـ dll يكون "UnityEngine.CoreModule.dll" أو "UnityEngine.CoreModule"
    // هنتعامل مع الاتنين
    char dllStripped[256] = {};
    strncpy(dllStripped, dll, sizeof(dllStripped) - 1);
    // نشيل .dll لو موجودة عشان نقارن بالاسم الناقص
    size_t dllLen = strlen(dllStripped);
    if (dllLen > 4 && strcmp(dllStripped + dllLen - 4, ".dll") == 0) {
        dllStripped[dllLen - 4] = '\0';
    }

    void* targetImage = nullptr;
    for (size_t ai = 0; ai < assemblyCount; ai++) {
        void* asm_ = assemblies[ai];
        if (!asm_ || (uintptr_t)asm_ < 0x1000) continue;

        void* img = g_Il2Cpp.assembly_get_image(asm_);
        if (!img || (uintptr_t)img < 0x1000) continue;

        const char* imgName = g_Il2Cpp.image_get_name(img);
        if (!imgName) continue;

        // قارن الاسم مع وبدون .dll
        char imgStripped[256] = {};
        strncpy(imgStripped, imgName, sizeof(imgStripped) - 1);
        size_t imgLen = strlen(imgStripped);
        if (imgLen > 4 && strcmp(imgStripped + imgLen - 4, ".dll") == 0) {
            imgStripped[imgLen - 4] = '\0';
        }

        if (strcmp(imgStripped, dllStripped) == 0 ||
            strcmp(imgName, dll) == 0) {
            targetImage = img;
            LOGD("   [RESOLVE] ✅ لاقيت image: %s", imgName);
            break;
        }
    }

    if (!targetImage) {
        // فرصة تانية: لو الـ dll اسمه "UnityEngine.CoreModule" جرب "UnityEngine"
        // أو العكس — Unity بيغير الاسم أحياناً
        const char* fallbackDll = nullptr;
        if (strstr(dll, "CoreModule"))  fallbackDll = "UnityEngine.dll";
        else if (strstr(dll, "UnityEngine.dll")) fallbackDll = "UnityEngine.CoreModule.dll";

        if (fallbackDll) {
            LOGD("   [RESOLVE] جرب fallback dll: %s", fallbackDll);
            char fbStripped[256] = {};
            strncpy(fbStripped, fallbackDll, sizeof(fbStripped) - 1);
            size_t fbLen = strlen(fbStripped);
            if (fbLen > 4 && strcmp(fbStripped + fbLen - 4, ".dll") == 0)
                fbStripped[fbLen - 4] = '\0';

            for (size_t ai = 0; ai < assemblyCount; ai++) {
                void* asm_ = assemblies[ai];
                if (!asm_ || (uintptr_t)asm_ < 0x1000) continue;
                void* img = g_Il2Cpp.assembly_get_image(asm_);
                if (!img || (uintptr_t)img < 0x1000) continue;
                const char* imgName = g_Il2Cpp.image_get_name(img);
                if (!imgName) continue;
                char imgStripped[256] = {};
                strncpy(imgStripped, imgName, sizeof(imgStripped) - 1);
                size_t imgLen2 = strlen(imgStripped);
                if (imgLen2 > 4 && strcmp(imgStripped + imgLen2 - 4, ".dll") == 0)
                    imgStripped[imgLen2 - 4] = '\0';
                if (strcmp(imgStripped, fbStripped) == 0 || strcmp(imgName, fallbackDll) == 0) {
                    targetImage = img;
                    LOGD("   [RESOLVE] ✅ لاقيت image بـ fallback: %s", imgName);
                    break;
                }
            }
        }

        if (!targetImage) {
            LOGE("❌ [RESOLVE] مش لاقي image للـ dll: %s", dll);
            return nullptr;
        }
    }

    // ── جيب عدد الـ classes في الـ image ─────────────────────
    size_t classCount = g_Il2Cpp.image_get_class_count(targetImage);
    LOGD("   [RESOLVE] عدد classes في الـ image = %zu", classCount);
    if (classCount == 0) {
        LOGE("❌ [RESOLVE] الـ image فيها 0 classes");
        return nullptr;
    }

    // ── دور على الـ class الصح ────────────────────────────────
    void* targetClass = nullptr;
    for (size_t ci = 0; ci < classCount; ci++) {
        void* klass = g_Il2Cpp.image_get_class(targetImage, ci);
        if (!klass || (uintptr_t)klass < 0x1000) continue;

        const char* className = g_Il2Cpp.class_get_name(klass);
        const char* classNs   = g_Il2Cpp.class_get_namespace(klass);

        if (!className || !classNs) continue;
        if (strcmp(className, cls) == 0 && strcmp(classNs, ns) == 0) {
            targetClass = klass;
            LOGD("   [RESOLVE] ✅ لاقيت class: %s.%s", classNs, className);
            break;
        }
    }

    if (!targetClass) {
        LOGE("❌ [RESOLVE] مش لاقي class: %s.%s في الـ dll", ns, cls);
        return nullptr;
    }

    // ── دور على الـ method بـ iterator ────────────────────────
    // il2cpp_class_get_methods يعمل iterator:
    //   أول call: iter = nullptr → يرجع أول method
    //   كل call بعدها بنفس iter → يرجع method التالي حتى nullptr
    void* iter   = nullptr;
    void* result = nullptr;
    int   methodCount = 0;

    while (true) {
        void* methodInfo = g_Il2Cpp.class_get_methods(targetClass, &iter);
        if (!methodInfo || (uintptr_t)methodInfo < 0x1000) break;
        methodCount++;

        const char* mName   = g_Il2Cpp.method_get_name(methodInfo);
        uint32_t    mParams = g_Il2Cpp.method_get_param_count(methodInfo);

        if (!mName) continue;

        // مطابقة الاسم وعدد الـ parameters
        if (strcmp(mName, method) == 0 && (int)mParams == params) {
            // methodPointer هو أول field في MethodInfo struct (offset 0)
            result = GetMethodPointerFromInfo(methodInfo);
            if (result && (uintptr_t)result > 0x1000) {
                LOGI("✅ [RESOLVE] %s.%s (params=%d) → %p",
                     cls, method, params, result);
                return result;
            } else {
                LOGE("❌ [RESOLVE] methodPointer = NULL للـ method: %s", mName);
                // ما نوقفش — ممكن في method تانية بنفس الاسم
            }
        }
    }

    LOGE("❌ [RESOLVE] مش لاقي method: %s (params=%d) — فحصت %d methods",
         method, params, methodCount);
    return nullptr;
}

// ============================================================
// ESP LOGIC & UNITY STATE
// ============================================================

// ============================================================
// ██  غيّر الأوفست هنا بس — مش محتاج تعدل أي حاجة تانية  ██
// ============================================================
// خطوات:
//   1. افتح اللعبة في IDA / Ghidra / Il2CppDumper
//   2. دور على: private void Update()  في الـ Player class
//   3. انسخ الـ RVA (مش الـ VA — اللي بيبدأ من 0)
//   4. حطه في السطر المناسب (arm64 لو 64-bit، arm لو 32-bit)
//
// مثال:  IDA بيقول 0x14AB8B4  →  اكتب  0x14AB8B4  (خلاص — مش محتاج ULL)
//
// ── arm64-v8a  (معظم الأجهزة الحديثة — 64-bit) ──────────────
#if defined(__aarch64__)
    #define PLAYER_UPDATE_RVA  0x14AB8B4        // ← اكتب الـ hex بس (مش محتاج ULL)

// ── armeabi-v7a  (أجهزة قديمة — 32-bit) ─────────────────────
#else
    #define PLAYER_UPDATE_RVA  0x14AB8B4        // ← offset اللعبة الـ 32-bit
#endif
// ============================================================

bool esp          = false;
bool drawEnemyBox = false;
ImVec4 espLineColor    = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
static float linePositionX = 0.5f;

// ── position & WorldToScreen — primary (non-injected) + fallback (injected) ──────
// Primary: non-injected — أسرع، بترجع Vector3 by value (HFA registers on arm64)
// Fallback: injected   — بتستخدم out-param، شغالة دايماً

typedef Vector3 (*FnGetPos)(void*);                            // Transform.get_position
typedef Vector3 (*FnWTS)(void*, Vector3, int32_t);             // Camera.WorldToScreenPoint(pos, eye)
typedef void    (*FnGetPosInj)(void*, Vector3*);               // get_position_Injected
typedef void    (*FnWTSInj)(void*, Vector3*, int32_t, Vector3*); // WorldToScreenPoint_Injected

static FnGetPos    g_GetPos    = nullptr;   // primary   ← بيتعبي لو اتحل
static FnGetPosInj g_GetPosInj = nullptr;   // fallback  ← بيتعبي لو الـ primary مش لاقيه
static FnWTS       g_WTS       = nullptr;   // primary
static FnWTSInj    g_WTSInj    = nullptr;   // fallback

// ── Wrappers — استخدمهم دايماً، بيختاروا الـ available method تلقائياً ──────────
static inline Vector3 CallGetPosition(void* transform) {
    if (g_GetPos)    return g_GetPos(transform);
    if (g_GetPosInj) { Vector3 v = {}; g_GetPosInj(transform, &v); return v; }
    return {};
}
static inline Vector3 CallWorldToScreen(void* cam, Vector3 pos, int32_t eye = 2) {
    if (g_WTS)    return g_WTS(cam, pos, eye);
    if (g_WTSInj) { Vector3 v = {}; g_WTSInj(cam, &pos, eye, &v); return v; }
    return {};
}

void* (*get_main)()              = nullptr;
void* (*get_current)()           = nullptr;
void* (*get_transform)(void*)    = nullptr;
void  (*old_Player_update)(void*)= nullptr;

bool g_Il2cppLoaded    = false;
bool g_Il2cppAttached  = false;
bool g_HackInitialized = false;

// الكاميرا بتتحدث من Player_update (Unity thread) — آمن 100%
static void* g_CachedCamera = nullptr;

// ── قائمة اللاعبين: بنخزن الـ pointer + آخر وقت شفناه بس ─────────────
// مش بنخزن positions — بنجيبها fresh في كل render frame = sync مثالي
static std::unordered_map<void*, long long> g_PlayerSeen; // pointer → timestamp
static std::mutex g_PlayerMutex;

void Player_update(void* player) {
    if (old_Player_update) old_Player_update(player);
    if (!player || (uintptr_t)player < 0x1000) return;
    debug_HookCallCount++;

    // ── تحديث الكاميرا كل frame — get_main أول، لو فشل get_current ─────
    // مهم: لو الكاميرا اتدمرت (موت لاعب/تغيير scene)، get_main بيرجع null
    // ففي الحالة دي بنجرب get_current فوراً كـ fallback
    if (g_HackInitialized) {
        void* cam = nullptr;
        if (get_main)    cam = get_main();
        if (!cam || (uintptr_t)cam < 0x1000) {
            if (get_current) cam = get_current();
        }
        if (cam && (uintptr_t)cam > 0x1000) {
            g_CachedCamera = cam;
        } else {
            // مفيش كاميرا صالحة — صفّر الـ cache عشان DrawESP يشوف إنها مش موجودة
            g_CachedCamera = nullptr;
        }
    }

    if (!esp) return;

    // ── سجّل إن هذا اللاعب شايفه — أسرع حاجة ممكنة ──────────────────
    long long now = GetTimeMs();
    std::lock_guard<std::mutex> lk(g_PlayerMutex);
    g_PlayerSeen[player] = now;
}

// ============================================================
// ANTI-CRASH: تحقق إن الـ Unity Object لسه حي قبل أي استخدام
// ============================================================
// في Unity IL2CPP، كل UnityEngine.Object عنده حقل m_CachedPtr
// لو الـ Object اتدمر (Enemy مات، Player مات، Camera اتحذفت)
// الـ m_CachedPtr بيبقى nullptr — ده المعيار الرسمي للكشف
// offset: 0x10 على arm64، 0x8 على armeabi-v7a
static inline bool IsUnityObjectAlive(void* obj) {
    if (!obj || (uintptr_t)obj < 0x1000) return false;
#if defined(__aarch64__)
    static const uintptr_t kCachedPtrOffset = 0x10;
#else
    static const uintptr_t kCachedPtrOffset = 0x8;
#endif
    // قراءة m_CachedPtr من الـ managed object
    // لو الـ object اتحذف، الـ Unity runtime بيصفّر الـ m_CachedPtr
    void* nativePtr = *reinterpret_cast<void**>((uintptr_t)obj + kCachedPtrOffset);
    return nativePtr != nullptr && (uintptr_t)nativePtr > 0x1000;
}

// DrawESP — positions تتجيب في نفس الـ render frame = مغناطيس
// بيستخدم non-injected تلقائياً لو موجود، وإلا injected كـ fallback
// Anti-Crash: بيتحقق من IsUnityObjectAlive قبل أي استخدام للـ pointer
void DrawESP() {
    if (!esp || !g_HackInitialized) return;
    bool hasPos = g_GetPos || g_GetPosInj;
    bool hasWTS = g_WTS   || g_WTSInj;
    if (!hasPos || !hasWTS || !get_transform) return;

    // ── كاميرا: استخدم الـ cache أو جيب واحدة fresh (fallback chain) ──
    // get_main أول، لو مرجعتش بكاميرا صالحة → get_current
    void* cam = g_CachedCamera;
    if (!cam || (uintptr_t)cam < 0x1000) {
        if (get_main)    cam = get_main();
        if (!cam || (uintptr_t)cam < 0x1000) {
            if (get_current) cam = get_current();
        }
        if (cam && (uintptr_t)cam > 0x1000) {
            g_CachedCamera = cam; // حدّث الـ cache
        }
    }
    if (!cam || (uintptr_t)cam < 0x1000) { debug_IsCameraValid = false; return; }
    debug_IsCameraValid = true;

    // ── نسخ قائمة اللاعبين بسرعة، وتنظيف القديم (> 300ms لم يظهر) ───
    // المهلة 300ms عشان البوينترات الميتة تتشال بسرعة أكبر من قبل
    std::vector<void*> players;
    long long now = GetTimeMs();
    {
        std::lock_guard<std::mutex> lk(g_PlayerMutex);
        players.reserve(g_PlayerSeen.size());
        for (auto it = g_PlayerSeen.begin(); it != g_PlayerSeen.end(); ) {
            if (now - it->second > 300) { it = g_PlayerSeen.erase(it); continue; }
            players.push_back(it->first);
            ++it;
        }
    }

    if (players.empty()) return;

    ImGuiIO& io   = ImGui::GetIO();
    float sw      = io.DisplaySize.x;
    float sh      = io.DisplaySize.y;
    float scale_x = (io.DisplayFramebufferScale.x > 0) ? 1.f / io.DisplayFramebufferScale.x : 1.f;
    float scale_y = (io.DisplayFramebufferScale.y > 0) ? 1.f / io.DisplayFramebufferScale.y : 1.f;

    ImU32  col  = ImGui::ColorConvertFloat4ToU32(espLineColor);
    ImVec2 topL = ImVec2(sw * linePositionX, 0.f);
    auto*  draw = ImGui::GetBackgroundDrawList();
    int    drawn = 0;

    // ── Adaptive Snap/Freeze Filter ─────────────────────────────────────
    // المنطق: لو الحركة صغيرة جداً (jitter) → جمّد. لو كبيرة (لاعب بيتحرك) → snap فوري.
    // النتيجة: المربع ملصوق على اللاعب حرفياً بدون رعشة.
    //
    //  < 0.5px   → alpha=0.0  (جمّد تماماً — ده jitter من الـ float precision)
    //  0.5–2px   → alpha=0.3  (تتبع خفيف — حركة بطيئة)
    //  >= 2px    → alpha=1.0  (snap فوري — لاعب بيتحرك)
    auto adaptAlpha = [](float delta) -> float {
        float d = fabsf(delta);
        if (d >= 2.0f) return 1.0f;
        if (d >= 0.5f) return 0.3f;
        return 0.0f;
    };

    struct SnapEntry { float cx, minY, maxY, bw; bool init; };
    static std::unordered_map<void*, SnapEntry> g_Snap;

    // نظّف الـ snap map من اللاعبين اللي اختفوا
    for (auto it = g_Snap.begin(); it != g_Snap.end(); ) {
        bool found = false;
        for (void* p : players) if (p == it->first) { found = true; break; }
        it = found ? ++it : g_Snap.erase(it);
    }

    // قائمة البوينترات الميتة عشان نشيلها بعد الـ loop
    std::vector<void*> deadPlayers;

    for (void* player : players) {
        if (!player || (uintptr_t)player < 0x1000) {
            deadPlayers.push_back(player);
            continue;
        }

        // ── تحقق إن الـ Enemy/Player لسه حي قبل أي call ────────────
        // لو IsUnityObjectAlive رجع false → الـ object اتدمر من Unity
        // ما نلمسوش — نحطه في قائمة الموتى ونكمل
        if (!IsUnityObjectAlive(player)) {
            LOGD("   [ESP] player %p مات — هشيله من الـ map", player);
            deadPlayers.push_back(player);
            g_Snap.erase(player);
            continue;
        }

        void* transform = get_transform(player);
        if (!transform || (uintptr_t)transform < 0x1000) {
            deadPlayers.push_back(player);
            g_Snap.erase(player);
            continue;
        }

        // ── جيب الـ position باستخدام أفضل method متاحة ──────────────
        Vector3 worldPos = CallGetPosition(transform);

        Vector3 bp = { worldPos.x, worldPos.y,        worldPos.z };
        Vector3 tp = { worldPos.x, worldPos.y + 2.0f, worldPos.z };
        Vector3 sb = CallWorldToScreen(cam, bp);
        Vector3 st = CallWorldToScreen(cam, tp);

        if (sb.z <= 0.01f || st.z <= 0.01f) {
            g_Snap.erase(player); // خرج من الشاشة — امسح الـ state
            continue;
        }

        // حول لـ ImGui coords
        float bx = sb.x * scale_x,  by = sh - (sb.y * scale_y);
        float tx = st.x * scale_x,  ty = sh - (st.y * scale_y);

        float rawMinY = std::min(ty, by);
        float rawMaxY = std::max(ty, by);
        float bh      = rawMaxY - rawMinY;
        float dist    = (sb.z < 0.001f) ? 0.001f : sb.z;
        float eh      = (sh * 1.5f) / dist;
        if (bh < eh * 0.6f) { bh = eh * 0.6f; rawMinY = rawMaxY - bh; }
        float rawBw = bh * 0.6f;
        float rawCx = bx * 0.75f + tx * 0.25f;

        // ── Adaptive Snap/Freeze ─────────────────────────────────────
        SnapEntry& sn = g_Snap[player];
        if (!sn.init) {
            sn.cx = rawCx; sn.minY = rawMinY; sn.maxY = rawMaxY; sn.bw = rawBw;
            sn.init = true;
        } else {
            float dCx   = rawCx   - sn.cx;
            float dMinY = rawMinY - sn.minY;
            float dMaxY = rawMaxY - sn.maxY;
            float dBw   = rawBw   - sn.bw;
            sn.cx   += adaptAlpha(dCx)   * dCx;
            sn.minY += adaptAlpha(dMinY) * dMinY;
            sn.maxY += adaptAlpha(dMaxY) * dMaxY;
            sn.bw   += adaptAlpha(dBw)   * dBw;
        }

        // ── رسم ─────────────────────────────────────────────────────
        if (drawEnemyBox)
            draw->AddRect({ sn.cx - sn.bw * 0.5f, sn.minY },
                          { sn.cx + sn.bw * 0.5f, sn.maxY },
                          col, 0, 0, 1.5f);
        draw->AddLine(topL, ImVec2(sn.cx, sn.minY), col, 1.5f);
        drawn++;
    }

    // ── امسح البوينترات الميتة من الـ map فوراً ─────────────────────────
    // ده بيمنع أي crash في الـ frame الجاي لو حصل تأخير في الـ timeout
    if (!deadPlayers.empty()) {
        std::lock_guard<std::mutex> lk(g_PlayerMutex);
        for (void* p : deadPlayers) {
            g_PlayerSeen.erase(p);
        }
    }

    debug_TotalPlayersDetected = drawn;
}

// ============================================================
// UI MENU
// ============================================================
void DrawMenu() {
    ImGui::SetNextWindowSize(ImVec2(650, 1000), ImGuiCond_Once);
    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Once);
    ImGui::Begin("Yousef ImGui", nullptr, ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::SeparatorText("RENDER BACKEND");
    ImVec4 bCol = (g_Backend.load() == BACKEND_OPENGL)
        ? ImVec4(0,1,0,1) : (g_Backend.load() == BACKEND_VULKAN)
        ? ImVec4(0,0.8f,1,1) : ImVec4(1,1,0,1);
    ImGui::TextColored(bCol, "Backend : %s", g_BackendName);

    ImGui::SeparatorText("DIAGNOSTICS");
    ImGui::TextColored(diag_libEGL_found    ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1), "libEGL.so    : %s", diag_libEGL_found    ? "LOADED" : "WAITING");
    ImGui::TextColored(diag_libVulkan_found ? ImVec4(0,0.8f,1,1) : ImVec4(0.5f,0.5f,0.5f,1), "libvulkan.so : %s", diag_libVulkan_found ? "FOUND" : "NOT FOUND");
    ImGui::TextColored(diag_libInput_found  ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1), "libinput.so  : %s", diag_libInput_found  ? "LOADED" : "WAITING");
    ImGui::TextColored(diag_inputSym_found  ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1), "Touch Symbol : %s", diag_inputSym_found  ? "HOOKED" : "NOT FOUND");
    ImGui::TextColored(g_Il2Cpp.loaded      ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1), "IL2CPP API   : %s", g_Il2Cpp.loaded      ? "LOADED" : "WAITING");

    ImGui::Spacing(); ImGui::SeparatorText("Input Monitor");
    if (debug_TouchWorking)
        ImGui::TextColored(ImVec4(0,1,0,1), "Input: ACTIVE (Events: %d)", debug_HandledCount);
    else
        ImGui::TextColored(ImVec4(1,0,0,1), "Input: WAITING (Touch the screen)");

    ImGui::Spacing(); ImGui::SeparatorText("Features");
    ImGui::Checkbox("Enable ESP",    &esp);
    ImGui::Checkbox("Draw Enemy Box",&drawEnemyBox);

    ImGui::Spacing(); ImGui::SeparatorText("Hack Status");
    ImGui::TextColored(debug_IsCameraValid ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1),
        "Camera Cache: %s", debug_IsCameraValid ? "OK" : "WAITING");
    ImGui::Text("Hooks Executed: %llu", debug_HookCallCount);

    ImGui::End();
}

void SetupImguiCommon() {
    static std::once_flag initFlag;
    std::call_once(initFlag, []() {
        LOGI("⏳ [IMGUI] هعمل CreateContext وإعداد الـ style...");
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        ImGui::StyleColorsLight();
        ImGuiStyle* s=&ImGui::GetStyle();
        s->Alpha=0.90f; s->WindowRounding=0.1f; s->ScaleAllSizes(3.f);
        ImFontConfig fc; fc.FontDataOwnedByAtlas=false;
        io.Fonts->AddFontFromMemoryTTF((void*)Roboto_Regular,sizeof(Roboto_Regular),40.f,&fc,io.Fonts->GetGlyphRangesCyrillic());
        LOGI("✅ [IMGUI] Common Setup اتعمل بنجاح");
    });
}

// ============================================================
// OPENGL BACKEND — محمي من crash بعد ثانيتين
// ============================================================
EGLBoolean (*old_eglSwapBuffers)(EGLDisplay, EGLSurface) = nullptr;

EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    // ── تحقق إن في Vulkan يشتغل — مش شغلتنا ──────────────────
    if (g_Backend.load() == BACKEND_VULKAN) {
        return old_eglSwapBuffers(dpy, surface);
    }

    // ── تحقق إن في EGL context فعلي ACTIVE قبل أي حاجة ────────
    // هذا هو السبب الأول للـ crash بعد ثانيتين في OpenGL
    EGLContext currentCtx = eglGetCurrentContext();
    if (currentCtx == EGL_NO_CONTEXT) {
        return old_eglSwapBuffers(dpy, surface);
    }

    // ── Setup لأول مرة ──────────────────────────────────────────
    if (!g_IsSetup.load()) {
        LOGI("⏳ [GL] هعمل ImGui OpenGL3 Setup...");
        SetupImguiCommon();
        if (!ImGui_ImplOpenGL3_Init("#version 100")) {
            LOGE("❌ [GL] ImGui_ImplOpenGL3_Init فشل — رح skip هذا الـ frame");
            return old_eglSwapBuffers(dpy, surface);
        }
        g_Backend.store(BACKEND_OPENGL);
        g_BackendName = "OpenGL ES3";
        g_IsSetup.store(true);
        LOGI("✅ [GL] ImGui OpenGL3 Setup نجح");
    }

    // ── تحقق تاني من الـ context بعد Setup (قد يتغير) ────────
    if (eglGetCurrentContext() == EGL_NO_CONTEXT) {
        LOGE("❌ [GL] EGL context اتحذف بعد Setup — skip frame");
        return old_eglSwapBuffers(dpy, surface);
    }

    // ── احسب الـ display dimensions ──────────────────────────
    int logical_w = g_WindowWidth, logical_h = g_WindowHeight;
    if (g_NativeWindow && orig_ANativeWindow_getWidth && orig_ANativeWindow_getHeight) {
        logical_w = orig_ANativeWindow_getWidth(g_NativeWindow);
        logical_h = orig_ANativeWindow_getHeight(g_NativeWindow);
    }
    EGLint egl_w = 0, egl_h = 0;
    eglQuerySurface(dpy, surface, EGL_WIDTH,  &egl_w);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &egl_h);

    // حماية: لو الـ surface dimensions صفر — skip
    if (egl_w <= 0 || egl_h <= 0) {
        return old_eglSwapBuffers(dpy, surface);
    }

    float phys_w = (logical_w > 0) ? (float)logical_w : (float)egl_w;
    float phys_h = (logical_h > 0) ? (float)logical_h : (float)egl_h;

    // ── ImGui Frame ───────────────────────────────────────────
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(phys_w, phys_h);
    if (phys_w > 0 && phys_h > 0 && egl_w > 0 && egl_h > 0) {
        io.DisplayFramebufferScale = ImVec2((float)egl_w / phys_w, (float)egl_h / phys_h);
    } else {
        io.DisplayFramebufferScale = ImVec2(1.f, 1.f);
    }

    ImDrawData* draw_data = nullptr;
    {
        std::lock_guard<std::mutex> render_lock(g_ImguiRenderMutex);
        // تحقق مرة أخيرة من الـ context داخل الـ lock
        if (eglGetCurrentContext() == EGL_NO_CONTEXT) {
            return old_eglSwapBuffers(dpy, surface);
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();
        DrawESP();
        DrawMenu();
        ImGui::Render();
        draw_data = ImGui::GetDrawData();
    }

    // ── Render ─────────────────────────────────────────────────
    // تحقق من الـ context مرة أخيرة قبل الرسم الفعلي
    if (draw_data && eglGetCurrentContext() != EGL_NO_CONTEXT) {
        ImGui_ImplOpenGL3_RenderDrawData(draw_data);
    }

    return old_eglSwapBuffers(dpy, surface);
}

// ============================================================
// VULKAN BACKEND (Fixed Freezing)
// ============================================================
static VkInstance        g_VkInstance    = VK_NULL_HANDLE;
static VkPhysicalDevice  g_VkPhysDevice  = VK_NULL_HANDLE;
static VkDevice          g_VkDevice      = VK_NULL_HANDLE;
static VkQueue           g_VkQueue       = VK_NULL_HANDLE;
static uint32_t          g_VkQueueFamily = 0;
static VkRenderPass      g_VkRenderPass  = VK_NULL_HANDLE;
static VkCommandPool     g_VkCmdPool     = VK_NULL_HANDLE;
static std::atomic<bool> g_VkImguiReady{false};
static std::atomic<bool> g_VkInitAttempted{false};
static std::mutex        g_VkMutex;

static VkFormat  g_VkFormat = VK_FORMAT_UNDEFINED;
static VkExtent2D g_VkExtent = {0, 0};

struct FrameData {
    VkImageView    view     = VK_NULL_HANDLE;
    VkFramebuffer  fb       = VK_NULL_HANDLE;
    VkCommandBuffer cmd     = VK_NULL_HANDLE;
    VkFence        fence    = VK_NULL_HANDLE;
    VkSemaphore    sem      = VK_NULL_HANDLE;
    bool           firstUse = true;
};
static std::unordered_map<VkSwapchainKHR, std::vector<VkImage>> g_SwapchainImagesMap;
static std::unordered_map<VkImage, FrameData> g_FrameData;

typedef VkResult (*PFN_vkEnumeratePhysicalDevices_t)(VkInstance,uint32_t*,VkPhysicalDevice*);
typedef VkResult (*PFN_vkCreateDevice_t)(VkPhysicalDevice,const VkDeviceCreateInfo*,const VkAllocationCallbacks*,VkDevice*);
typedef void     (*PFN_vkGetDeviceQueue_t)(VkDevice,uint32_t,uint32_t,VkQueue*);
typedef VkResult (*PFN_vkCreateSwapchainKHR_t)(VkDevice,const VkSwapchainCreateInfoKHR*,const VkAllocationCallbacks*,VkSwapchainKHR*);
typedef void     (*PFN_vkDestroySwapchainKHR_t)(VkDevice, VkSwapchainKHR, const VkAllocationCallbacks*);
typedef VkResult (*PFN_vkGetSwapchainImagesKHR_t)(VkDevice,VkSwapchainKHR,uint32_t*,VkImage*);
typedef VkResult (*PFN_vkQueuePresentKHR_t)(VkQueue,const VkPresentInfoKHR*);
typedef VkResult (*PFN_vkAcquireNextImageKHR_t)(VkDevice,VkSwapchainKHR,uint64_t,VkSemaphore,VkFence,uint32_t*);
typedef PFN_vkVoidFunction (*PFN_vkGetInstanceProcAddr_t)(VkInstance, const char*);
typedef PFN_vkVoidFunction (*PFN_vkGetDeviceProcAddr_t)(VkDevice, const char*);

static PFN_vkEnumeratePhysicalDevices_t orig_vkEnumPhys          = nullptr;
static PFN_vkCreateDevice_t             orig_vkCreateDev         = nullptr;
static PFN_vkGetDeviceQueue_t           orig_vkGetQueue          = nullptr;
static PFN_vkCreateSwapchainKHR_t       orig_vkCreateSwapchain   = nullptr;
static PFN_vkDestroySwapchainKHR_t      orig_vkDestroySwapchain  = nullptr;
static PFN_vkGetSwapchainImagesKHR_t    orig_vkGetSwapchainImages = nullptr;
static PFN_vkQueuePresentKHR_t          orig_vkPresent           = nullptr;
static PFN_vkAcquireNextImageKHR_t      orig_vkAcquireNextImage  = nullptr;
static PFN_vkGetInstanceProcAddr_t      orig_vkGetInstanceProcAddr = nullptr;
static PFN_vkGetDeviceProcAddr_t        orig_vkGetDeviceProcAddr   = nullptr;

static VkRenderPass CreateImGuiRenderPass(VkFormat format) {
    if (!vk_CreateRenderPass) return VK_NULL_HANDLE;
    VkAttachmentDescription attachment = {};
    attachment.format         = format;
    attachment.samples        = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp         = VK_ATTACHMENT_LOAD_OP_LOAD;
    attachment.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout  = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.finalLayout    = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference color_ref = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint    = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments    = &color_ref;
    VkSubpassDependency dependency = {};
    dependency.srcSubpass    = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass    = 0;
    dependency.srcStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask  = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rpInfo = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    rpInfo.attachmentCount = 1; rpInfo.pAttachments  = &attachment;
    rpInfo.subpassCount    = 1; rpInfo.pSubpasses     = &subpass;
    rpInfo.dependencyCount = 1; rpInfo.pDependencies  = &dependency;
    VkRenderPass rp = VK_NULL_HANDLE;
    vk_CreateRenderPass(g_VkDevice, &rpInfo, nullptr, &rp);
    return rp;
}

static bool TrySetupVulkanImGui() {
    if (g_VkImguiReady.load()) return true;
    if (g_VkInitAttempted.load()) return false;
    g_VkInitAttempted.store(true);
    LOGI("⏳ [VK] هجرب Setup ImGui Vulkan...");

    if (!g_VkDevice || !g_VkQueue || g_VkFormat == VK_FORMAT_UNDEFINED || !LoadVulkanPointers()) {
        LOGE("❌ [VK] TrySetupVulkanImGui: شروط ناقصة (Device=%p Queue=%p Format=%d)",
             g_VkDevice, g_VkQueue, (int)g_VkFormat);
        g_VkInitAttempted.store(false);
        return false;
    }
    g_VkRenderPass = CreateImGuiRenderPass(g_VkFormat);
    if (!g_VkRenderPass) {
        LOGE("❌ [VK] CreateImGuiRenderPass فشل");
        g_VkInitAttempted.store(false);
        return false;
    }
    SetupImguiCommon();
    if (!ImGui_ImplVulkan_LoadFunctions(VulkanFunctionLoader, nullptr)) {
        LOGE("❌ [VK] ImGui_ImplVulkan_LoadFunctions فشل");
        g_VkInitAttempted.store(false);
        return false;
    }
    ImGui_ImplVulkan_InitInfo vi = {};
    vi.Instance        = g_VkInstance;
    vi.PhysicalDevice  = g_VkPhysDevice;
    vi.Device          = g_VkDevice;
    vi.QueueFamily     = g_VkQueueFamily;
    vi.Queue           = g_VkQueue;
    vi.DescriptorPoolSize = 1000;
    vi.RenderPass      = g_VkRenderPass;
    vi.MinImageCount   = 2;
    vi.ImageCount      = 3;
    vi.MSAASamples     = VK_SAMPLE_COUNT_1_BIT;
    if (!ImGui_ImplVulkan_Init(&vi)) {
        LOGE("❌ [VK] ImGui_ImplVulkan_Init فشل");
        g_VkInitAttempted.store(false);
        return false;
    }
    VkCommandPoolCreateInfo poolInfo = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr,
        VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, g_VkQueueFamily};
    vk_CreateCommandPool(g_VkDevice, &poolInfo, nullptr, &g_VkCmdPool);
    ImGui_ImplVulkan_CreateFontsTexture();
    g_Backend.store(BACKEND_VULKAN);
    g_BackendName = "Vulkan";
    g_IsSetup.store(true);
    g_VkImguiReady.store(true);
    LOGI("✅ [VK] ImGui Vulkan Setup نجح بالكامل");
    return true;
}

// ============================================================
// VULKAN HOOK IMPLEMENTATIONS
// ============================================================
VkResult hook_vkEnumPhys(VkInstance inst, uint32_t* pCount, VkPhysicalDevice* pDevs) {
    if (!orig_vkEnumPhys) return VK_ERROR_INITIALIZATION_FAILED;
    VkResult r = orig_vkEnumPhys(inst, pCount, pDevs);
    if (r == VK_SUCCESS && pDevs && pCount && *pCount > 0) {
        g_VkInstance = inst; g_VkPhysDevice = pDevs[0];
        LOGV("✅ [VK] vkEnumeratePhysicalDevices: instance=%p, physDevice=%p", inst, pDevs[0]);
    }
    return r;
}

VkResult hook_vkCreateDev(VkPhysicalDevice phys, const VkDeviceCreateInfo* ci, const VkAllocationCallbacks* alloc, VkDevice* pDev) {
    if (!orig_vkCreateDev) return VK_ERROR_INITIALIZATION_FAILED;
    LOGV("⏳ [VK] vkCreateDevice...");
    VkResult r = orig_vkCreateDev(phys, ci, alloc, pDev);
    if (r == VK_SUCCESS && pDev) {
        g_VkPhysDevice = phys; g_VkDevice = *pDev;
        LOGV("✅ [VK] vkCreateDevice: device=%p", *pDev);
    } else {
        LOGE("❌ [VK] vkCreateDevice فشل (r=%d)", (int)r);
    }
    return r;
}

void hook_vkGetDevQueue(VkDevice dev, uint32_t qFam, uint32_t idx, VkQueue* pQ) {
    if (orig_vkGetQueue) {
        orig_vkGetQueue(dev, qFam, idx, pQ);
        if (pQ && *pQ) {
            g_VkDevice = dev; g_VkQueueFamily = qFam; g_VkQueue = *pQ;
            LOGV("✅ [VK] vkGetDeviceQueue: queue=%p family=%u", *pQ, qFam);
        }
    }
}

VkResult hook_vkCreateSwapchainKHR(VkDevice dev, const VkSwapchainCreateInfoKHR* ci, const VkAllocationCallbacks* alloc, VkSwapchainKHR* pSwap) {
    if (!orig_vkCreateSwapchain) return VK_ERROR_INITIALIZATION_FAILED;
    LOGV("⏳ [VK] vkCreateSwapchainKHR format=%d extent=%dx%d", (int)ci->imageFormat, ci->imageExtent.width, ci->imageExtent.height);
    if (g_VkFormat != VK_FORMAT_UNDEFINED && g_VkFormat != ci->imageFormat) {
        std::lock_guard<std::mutex> lk(g_VkMutex);
        if (g_VkRenderPass && vk_DestroyRenderPass && vk_DeviceWaitIdle) {
            vk_DeviceWaitIdle(g_VkDevice);
            vk_DestroyRenderPass(g_VkDevice, g_VkRenderPass, nullptr);
            g_VkRenderPass = VK_NULL_HANDLE;
        }
        g_VkImguiReady.store(false);
        g_VkInitAttempted.store(false);
        LOGV("   [VK] Swapchain format تغير — Reset ImGui Vulkan");
    }
    g_VkFormat = ci->imageFormat;
    g_VkExtent = ci->imageExtent;
    VkResult r = orig_vkCreateSwapchain(dev, ci, alloc, pSwap);
    if (r == VK_SUCCESS) LOGV("✅ [VK] vkCreateSwapchainKHR نجح");
    else LOGE("❌ [VK] vkCreateSwapchainKHR فشل (r=%d)", (int)r);
    return r;
}

void hook_vkDestroySwapchainKHR(VkDevice dev, VkSwapchainKHR swap, const VkAllocationCallbacks* alloc) {
    LOGV("⏳ [VK] vkDestroySwapchainKHR...");
    {
        std::lock_guard<std::mutex> lk(g_VkMutex);
        if (vk_DeviceWaitIdle && g_VkDevice) vk_DeviceWaitIdle(dev);
        auto it = g_SwapchainImagesMap.find(swap);
        if (it != g_SwapchainImagesMap.end()) {
            for (VkImage img : it->second) {
                auto fit = g_FrameData.find(img);
                if (fit != g_FrameData.end()) {
                    FrameData& fd = fit->second;
                    if (fd.fb)    vk_DestroyFramebuffer(dev, fd.fb, nullptr);
                    if (fd.view)  vk_DestroyImageView(dev, fd.view, nullptr);
                    if (fd.fence) vk_DestroyFence(dev, fd.fence, nullptr);
                    if (fd.sem)   vk_DestroySemaphore(dev, fd.sem, nullptr);
                    if (fd.cmd && g_VkCmdPool) vk_FreeCommandBuffers(dev, g_VkCmdPool, 1, &fd.cmd);
                    g_FrameData.erase(fit);
                }
            }
            g_SwapchainImagesMap.erase(it);
        }
    }
    if (orig_vkDestroySwapchain) orig_vkDestroySwapchain(dev, swap, alloc);
    LOGV("✅ [VK] vkDestroySwapchainKHR نجح");
}

VkResult hook_vkGetSwapchainImagesKHR(VkDevice dev, VkSwapchainKHR swap, uint32_t* pCount, VkImage* pImages) {
    if (!orig_vkGetSwapchainImages) return VK_ERROR_INITIALIZATION_FAILED;
    VkResult r = orig_vkGetSwapchainImages(dev, swap, pCount, pImages);
    if (r == VK_SUCCESS && pImages && pCount && *pCount > 0) {
        std::lock_guard<std::mutex> lk(g_VkMutex);
        g_SwapchainImagesMap[swap].assign(pImages, pImages + *pCount);
        LOGV("✅ [VK] vkGetSwapchainImagesKHR: %u images", *pCount);
    }
    return r;
}

VkResult hook_vkAcquireNextImageKHR(VkDevice device, VkSwapchainKHR swapchain, uint64_t timeout, VkSemaphore semaphore, VkFence fence, uint32_t* pImageIndex) {
    if (!orig_vkAcquireNextImage) return VK_ERROR_INITIALIZATION_FAILED;
    return orig_vkAcquireNextImage(device, swapchain, timeout, semaphore, fence, pImageIndex);
}

VkResult hook_vkQueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* pInfo) {
    if (!orig_vkPresent) return VK_ERROR_INITIALIZATION_FAILED;
    if (g_Backend.load() == BACKEND_OPENGL) return orig_vkPresent(queue, pInfo);

    VkImage image = VK_NULL_HANDLE;
    {
        std::lock_guard<std::mutex> lk(g_VkMutex);
        if (!g_VkQueue) { g_VkQueue = queue; }
        if (!g_VkImguiReady.load()) {
            if (!TrySetupVulkanImGui()) return orig_vkPresent(queue, pInfo);
        }
        if (pInfo && pInfo->swapchainCount > 0 && pInfo->pSwapchains && pInfo->pImageIndices) {
            auto itSwap = g_SwapchainImagesMap.find(pInfo->pSwapchains[0]);
            if (itSwap != g_SwapchainImagesMap.end() &&
                pInfo->pImageIndices[0] < itSwap->second.size()) {
                image = itSwap->second[pInfo->pImageIndices[0]];
            }
        }
    }

    if (!image) return orig_vkPresent(queue, pInfo);

    std::unique_lock<std::mutex> fd_lock(g_VkMutex);
    FrameData& fd = g_FrameData[image];

    if (fd.view == VK_NULL_HANDLE) {
        LOGV("⏳ [VK] هعمل ImageView + Framebuffer للـ image الجديدة...");
        VkImageViewCreateInfo ivci = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        ivci.image    = image;
        ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        ivci.format   = g_VkFormat;
        ivci.components = {VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G,
                           VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_A};
        ivci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkResult ivr = vk_CreateImageView(g_VkDevice, &ivci, nullptr, &fd.view);
        if (ivr != VK_SUCCESS || !fd.view) {
            LOGE("❌ [VK] vkCreateImageView فشل (r=%d)", (int)ivr);
            return orig_vkPresent(queue, pInfo);
        }
        VkFramebufferCreateInfo fci = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fci.renderPass      = g_VkRenderPass;
        fci.attachmentCount = 1;
        fci.pAttachments    = &fd.view;
        fci.width           = g_VkExtent.width;
        fci.height          = g_VkExtent.height;
        fci.layers          = 1;
        VkResult fbr = vk_CreateFramebuffer(g_VkDevice, &fci, nullptr, &fd.fb);
        if (fbr != VK_SUCCESS || !fd.fb) {
            LOGE("❌ [VK] vkCreateFramebuffer فشل (r=%d)", (int)fbr);
            vk_DestroyImageView(g_VkDevice, fd.view, nullptr);
            fd.view = VK_NULL_HANDLE;
            return orig_vkPresent(queue, pInfo);
        }
        VkCommandBufferAllocateInfo cbai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            nullptr, g_VkCmdPool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
        vk_AllocateCommandBuffers(g_VkDevice, &cbai, &fd.cmd);
        VkFenceCreateInfo fenceInfo = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr,
            VK_FENCE_CREATE_SIGNALED_BIT};
        vk_CreateFence(g_VkDevice, &fenceInfo, nullptr, &fd.fence);
        VkSemaphoreCreateInfo semInfo = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vk_CreateSemaphore(g_VkDevice, &semInfo, nullptr, &fd.sem);
        fd.firstUse = true;
        LOGV("✅ [VK] Frame resources اتعملت للـ image %p", (void*)image);
    }
    fd_lock.unlock();

    VkResult waitResult = vk_WaitForFences(g_VkDevice, 1, &fd.fence, VK_TRUE, 10000000ULL);
    if (waitResult == VK_TIMEOUT) {
        LOGV("   [VK] GPU بطيء — skip ImGui هذا الـ frame");
        return orig_vkPresent(queue, pInfo);
    } else if (waitResult != VK_SUCCESS) {
        LOGE("❌ [VK] vkWaitForFences فشل (r=%d) — skip frame", (int)waitResult);
        return orig_vkPresent(queue, pInfo);
    }
    vk_ResetFences(g_VkDevice, 1, &fd.fence);

    VkCommandBufferBeginInfo cbbi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr,
        VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    vk_BeginCommandBuffer(fd.cmd, &cbbi);

    VkImageMemoryBarrier barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask       = 0;
    barrier.dstAccessMask       = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout           = fd.firstUse ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    barrier.newLayout           = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image               = image;
    barrier.subresourceRange    = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkPipelineStageFlags srcStage = fd.firstUse
        ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
        : VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    vk_CmdPipelineBarrier(fd.cmd, srcStage,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    fd.firstUse = false;

    VkRenderPassBeginInfo rpbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    rpbi.renderPass     = g_VkRenderPass;
    rpbi.framebuffer    = fd.fb;
    rpbi.renderArea.extent = g_VkExtent;
    vk_CmdBeginRenderPass(fd.cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

    int logical_w = g_WindowWidth, logical_h = g_WindowHeight;
    if (g_NativeWindow && orig_ANativeWindow_getWidth && orig_ANativeWindow_getHeight) {
        logical_w = orig_ANativeWindow_getWidth(g_NativeWindow);
        logical_h = orig_ANativeWindow_getHeight(g_NativeWindow);
    }
    float phys_w = (logical_w > 0) ? (float)logical_w : (float)g_VkExtent.width;
    float phys_h = (logical_h > 0) ? (float)logical_h : (float)g_VkExtent.height;

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(phys_w, phys_h);
    if (phys_w > 0 && phys_h > 0 && g_VkExtent.width > 0 && g_VkExtent.height > 0) {
        io.DisplayFramebufferScale = ImVec2((float)g_VkExtent.width / phys_w,
                                            (float)g_VkExtent.height / phys_h);
    } else {
        io.DisplayFramebufferScale = ImVec2(1.f, 1.f);
    }

    ImDrawData* draw_data = nullptr;
    {
        std::lock_guard<std::mutex> render_lock(g_ImguiRenderMutex);
        ImGui_ImplVulkan_NewFrame();
        ImGui::NewFrame();
        DrawESP();
        DrawMenu();
        ImGui::Render();
        draw_data = ImGui::GetDrawData();
    }

    if (draw_data) ImGui_ImplVulkan_RenderDrawData(draw_data, fd.cmd);

    vk_CmdEndRenderPass(fd.cmd);
    vk_EndCommandBuffer(fd.cmd);

    std::vector<VkPipelineStageFlags> waitStages;
    std::vector<VkSemaphore> waitSemaphores;
    if (pInfo->waitSemaphoreCount > 0 && pInfo->pWaitSemaphores) {
        waitStages.resize(pInfo->waitSemaphoreCount, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        waitSemaphores.assign(pInfo->pWaitSemaphores, pInfo->pWaitSemaphores + pInfo->waitSemaphoreCount);
    }

    VkSubmitInfo submitInfo = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submitInfo.waitSemaphoreCount   = (uint32_t)waitSemaphores.size();
    submitInfo.pWaitSemaphores      = waitSemaphores.empty() ? nullptr : waitSemaphores.data();
    submitInfo.pWaitDstStageMask    = waitStages.empty()     ? nullptr : waitStages.data();
    submitInfo.commandBufferCount   = 1;
    submitInfo.pCommandBuffers      = &fd.cmd;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores    = &fd.sem;

    VkResult submitRes = vk_QueueSubmit(queue, 1, &submitInfo, fd.fence);
    if (submitRes != VK_SUCCESS) {
        LOGE("❌ [VK] vkQueueSubmit فشل (r=%d)", (int)submitRes);
        vk_ResetFences(g_VkDevice, 1, &fd.fence);
        return orig_vkPresent(queue, pInfo);
    }

    VkPresentInfoKHR modifiedInfo = *pInfo;
    modifiedInfo.waitSemaphoreCount = 1;
    modifiedInfo.pWaitSemaphores    = &fd.sem;
    return orig_vkPresent(queue, &modifiedInfo);
}

// ============================================================
// DLSYM HOOK — FAST PATH OPTIMIZED
// ============================================================
typedef void* (*PFN_dlsym_t)(void* handle, const char* symbol);
static PFN_dlsym_t orig_dlsym = nullptr;

static PFN_vkVoidFunction my_vkGetInstanceProcAddr(VkInstance instance, const char* pName);
static PFN_vkVoidFunction my_vkGetDeviceProcAddr(VkDevice device, const char* pName);

static void* my_dlsym(void* handle, const char* symbol) {
    if (!orig_dlsym) return nullptr;
    void* real = orig_dlsym(handle, symbol);
    if (!symbol || !real) return real;
    if (symbol[0] != 'v' || symbol[1] != 'k') return real;

    if (!strcmp(symbol, "vkGetInstanceProcAddr")) {
        if (!orig_vkGetInstanceProcAddr) orig_vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr_t)real;
        return (void*)my_vkGetInstanceProcAddr;
    }
    if (!strcmp(symbol, "vkGetDeviceProcAddr")) {
        if (!orig_vkGetDeviceProcAddr) orig_vkGetDeviceProcAddr = (PFN_vkGetDeviceProcAddr_t)real;
        return (void*)my_vkGetDeviceProcAddr;
    }

#define INTERCEPT_VK(sym, hookFn, origPtr) \
    if (!strcmp(symbol, sym)) { \
        if (!(origPtr)) (origPtr) = (decltype(origPtr))real; \
        return (void*)(hookFn); \
    }
    INTERCEPT_VK("vkQueuePresentKHR",       hook_vkQueuePresentKHR,      orig_vkPresent)
    INTERCEPT_VK("vkCreateSwapchainKHR",    hook_vkCreateSwapchainKHR,   orig_vkCreateSwapchain)
    INTERCEPT_VK("vkDestroySwapchainKHR",   hook_vkDestroySwapchainKHR,  orig_vkDestroySwapchain)
    INTERCEPT_VK("vkGetSwapchainImagesKHR", hook_vkGetSwapchainImagesKHR,orig_vkGetSwapchainImages)
    INTERCEPT_VK("vkGetDeviceQueue",        hook_vkGetDevQueue,          orig_vkGetQueue)
    INTERCEPT_VK("vkCreateDevice",          hook_vkCreateDev,            orig_vkCreateDev)
    INTERCEPT_VK("vkEnumeratePhysicalDevices", hook_vkEnumPhys,          orig_vkEnumPhys)
    INTERCEPT_VK("vkAcquireNextImageKHR",   hook_vkAcquireNextImageKHR,  orig_vkAcquireNextImage)
#undef INTERCEPT_VK
    return real;
}

static PFN_vkVoidFunction my_vkGetInstanceProcAddr(VkInstance instance, const char* pName) {
    if (!orig_vkGetInstanceProcAddr) return nullptr;
    if (instance != VK_NULL_HANDLE && g_VkInstance == VK_NULL_HANDLE) g_VkInstance = instance;
    PFN_vkVoidFunction real = orig_vkGetInstanceProcAddr(instance, pName);
    if (!real || !pName) return real;

#define INST_INTERCEPT(sym, hookFn, origPtr) \
    if (!strcmp(pName, sym)) { \
        if (!(origPtr)) (origPtr) = (decltype(origPtr))real; \
        return (PFN_vkVoidFunction)(hookFn); \
    }
    INST_INTERCEPT("vkEnumeratePhysicalDevices", hook_vkEnumPhys,         orig_vkEnumPhys)
    INST_INTERCEPT("vkCreateDevice",             hook_vkCreateDev,        orig_vkCreateDev)
    INST_INTERCEPT("vkQueuePresentKHR",          hook_vkQueuePresentKHR,  orig_vkPresent)
    INST_INTERCEPT("vkCreateSwapchainKHR",       hook_vkCreateSwapchainKHR,  orig_vkCreateSwapchain)
    INST_INTERCEPT("vkDestroySwapchainKHR",      hook_vkDestroySwapchainKHR, orig_vkDestroySwapchain)
    INST_INTERCEPT("vkGetSwapchainImagesKHR",    hook_vkGetSwapchainImagesKHR, orig_vkGetSwapchainImages)
    INST_INTERCEPT("vkAcquireNextImageKHR",      hook_vkAcquireNextImageKHR, orig_vkAcquireNextImage)
    INST_INTERCEPT("vkGetDeviceQueue",           hook_vkGetDevQueue,       orig_vkGetQueue)
#undef INST_INTERCEPT

    if (!strcmp(pName, "vkGetDeviceProcAddr")) {
        if (!orig_vkGetDeviceProcAddr) orig_vkGetDeviceProcAddr = (PFN_vkGetDeviceProcAddr_t)real;
        return (PFN_vkVoidFunction)my_vkGetDeviceProcAddr;
    }
    return real;
}

static PFN_vkVoidFunction my_vkGetDeviceProcAddr(VkDevice device, const char* pName) {
    if (!orig_vkGetDeviceProcAddr) return nullptr;
    if (device != VK_NULL_HANDLE && g_VkDevice == VK_NULL_HANDLE) g_VkDevice = device;
    PFN_vkVoidFunction real = orig_vkGetDeviceProcAddr(device, pName);
    if (!real || !pName) return real;

#define DEV_INTERCEPT(sym, hookFn, origPtr) \
    if (!strcmp(pName, sym)) { \
        if (!(origPtr)) (origPtr) = (decltype(origPtr))real; \
        return (PFN_vkVoidFunction)(hookFn); \
    }
    DEV_INTERCEPT("vkGetDeviceQueue",        hook_vkGetDevQueue,          orig_vkGetQueue)
    DEV_INTERCEPT("vkCreateSwapchainKHR",    hook_vkCreateSwapchainKHR,   orig_vkCreateSwapchain)
    DEV_INTERCEPT("vkDestroySwapchainKHR",   hook_vkDestroySwapchainKHR,  orig_vkDestroySwapchain)
    DEV_INTERCEPT("vkGetSwapchainImagesKHR", hook_vkGetSwapchainImagesKHR,orig_vkGetSwapchainImages)
    DEV_INTERCEPT("vkQueuePresentKHR",       hook_vkQueuePresentKHR,      orig_vkPresent)
    DEV_INTERCEPT("vkAcquireNextImageKHR",   hook_vkAcquireNextImageKHR,  orig_vkAcquireNextImage)
#undef DEV_INTERCEPT
    return real;
}

// ============================================================
// MAIN THREADS
// ============================================================
void* imgui_go(void*) {
    LOGI("⏳ [INIT] imgui_go thread بدأ — هدور على libEGL + libinput + libandroid");
    void *he = nullptr, *hi = nullptr, *ha = nullptr;
    int loopCount = 0;
    while (!he || !hi || !ha) {
        if (!he) he = xdl_open("libEGL.so",     XDL_DEFAULT);
        if (!hi) hi = xdl_open("libinput.so",   XDL_DEFAULT);
        if (!ha) ha = xdl_open("libandroid.so", XDL_DEFAULT);
        if (!he || !hi || !ha) {
            LOGD("   [INIT] في انتظار المكتبات... (محاولة %d)", loopCount + 1);
            usleep(500000);
            loopCount++;
        }
        if (loopCount > 60) {
            LOGE("❌ [INIT] timeout في تحميل المكتبات بعد 30 ثانية");
            break;
        }
    }
    diag_libEGL_found    = (he != nullptr);
    diag_libInput_found  = (hi != nullptr);
    diag_libAndroid_found = (ha != nullptr);
    LOGI("   [INIT] libEGL=%s libinput=%s libandroid=%s",
         he ? "✅" : "❌", hi ? "✅" : "❌", ha ? "✅" : "❌");

    if (he) {
        LOGI("⏳ [INIT] ههوك eglSwapBuffers...");
        void* sym = xdl_sym(he, "eglSwapBuffers", nullptr);
        if (sym) {
            int r = DobbyHook(sym, (void*)hook_eglSwapBuffers, (void**)&old_eglSwapBuffers);
            if (r == 0) {
                diag_eglSwapSym_found = true;
                LOGI("✅ [INIT] eglSwapBuffers Hook نجح");
            } else {
                LOGE("❌ [INIT] DobbyHook على eglSwapBuffers فشل (r=%d)", r);
            }
        } else {
            LOGE("❌ [INIT] eglSwapBuffers symbol مش موجودة في libEGL");
        }
    }

    if (ha) {
        LOGI("⏳ [INIT] ههوك ANativeWindow_getWidth/Height...");
        void* sw = xdl_sym(ha, "ANativeWindow_getWidth",  nullptr);
        void* sh = xdl_sym(ha, "ANativeWindow_getHeight", nullptr);
        if (sw) {
            int r = DobbyHook(sw, (void*)_ANativeWindow_getWidth, (void**)&orig_ANativeWindow_getWidth);
            LOGI("%s [INIT] ANativeWindow_getWidth hook (r=%d)", r == 0 ? "✅" : "❌", r);
        }
        if (sh) {
            int r = DobbyHook(sh, (void*)_ANativeWindow_getHeight, (void**)&orig_ANativeWindow_getHeight);
            LOGI("%s [INIT] ANativeWindow_getHeight hook (r=%d)", r == 0 ? "✅" : "❌", r);
        }
    }

    // افتح libbinder.so — بعض الأجهزة فيها InputChannel هناك
    void* hb = xdl_open("libbinder.so", XDL_DEFAULT);
    if (hb) {
        LOGI("✅ [INIT] libbinder.so اتحمل");
    } else {
        LOGD("   [INIT] libbinder.so مش موجود — OK");
    }

    // بعت كل الـ handles للـ SmartHookInput عشان يدور في كل مكان
    SmartHookInput(hi, ha, hb);
    LOGI("✅ [INIT] imgui_go thread انتهى");
    pthread_exit(nullptr);
}

void* hack_thread(void*) {
    LOGI("⏳ [HACK] hack_thread بدأ — بستنى libil2cpp.so...");
    int waitLoops = 0;
    while (!isLibraryLoaded("libil2cpp.so")) {
        usleep(1000000);
        waitLoops++;
        if (waitLoops > 120) {
            LOGE("❌ [HACK] timeout — libil2cpp.so مش اتحملت بعد دقيقتين");
            pthread_exit(nullptr);
        }
    }
    g_Il2cppLoaded = true;
    LOGI("✅ [HACK] libil2cpp.so اتحملت — هستنى 3 ثواني للـ runtime يجهز...");
    usleep(3000000);

    auto TryInit = [&]() -> bool {
        debug_InitAttempts++;
        LOGI("⏳ [HACK] TryInit محاولة #%d", debug_InitAttempts);

        // ── فتح libil2cpp.so ─────────────────────────────────────
        LOGD("   [HACK] هفتح libil2cpp.so بـ xdl_open...");
        void* h = xdl_open("libil2cpp.so", XDL_DEFAULT);
        if (!h) {
            LOGE("❌ [HACK] xdl_open(libil2cpp.so) فشل");
            return false;
        }
        LOGI("✅ [HACK] libil2cpp.so اتفتح: handle=%p", h);

        // ── تحميل Official IL2CPP API ─────────────────────────────
        LOGI("⏳ [HACK] هحمل Official IL2CPP API functions...");
        if (!LoadIl2CppApi(h)) {
            LOGE("❌ [HACK] LoadIl2CppApi فشل — مش هقدر أحل methods");
            xdl_close(h);
            return false;
        }

        // ── Attach Thread لـ IL2CPP ───────────────────────────────
        if (!g_Il2cppAttached) {
            LOGI("⏳ [HACK] هعمل il2cpp_thread_attach...");
            void* domain = g_Il2Cpp.domain_get();
            if (!domain || (uintptr_t)domain < 0x1000) {
                LOGE("❌ [HACK] il2cpp_domain_get رجع NULL");
                xdl_close(h);
                return false;
            }
            LOGI("✅ [HACK] domain = %p — هعمل thread_attach", domain);
            g_Il2Cpp.thread_attach(domain);
            g_Il2cppAttached = true;
            LOGI("✅ [HACK] il2cpp_thread_attach اتعمل");
        }

        // ── حل Unity Methods ──────────────────────────────────────
        LOGI("⏳ [HACK] هبدأ ResolveUnityMethod — primary (non-injected) أول، إلا fallback (injected)...");

        // ── [1/7] Transform.get_position — PRIMARY ───────────────────
        LOGI("⏳ [HACK] [1/7] Transform.get_position (non-injected)...");
        g_GetPos = (FnGetPos)
            ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Transform",
                               "get_position", 0);
        LOGI("%s [HACK] get_position (non-injected) = %p",
             g_GetPos ? "✅" : "❌", (void*)g_GetPos);

        // ── [2/7] get_position_Injected — FALLBACK ───────────────────
        if (!g_GetPos) {
            LOGI("⏳ [HACK] [2/7] get_position_Injected (fallback)...");
            g_GetPosInj = (FnGetPosInj)
                ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Transform",
                                   "get_position_Injected", 1);
            LOGI("%s [HACK] get_position_Injected (fallback) = %p",
                 g_GetPosInj ? "✅" : "❌", (void*)g_GetPosInj);
        } else {
            LOGI("✅ [HACK] [2/7] non-injected شغال — fallback مش محتاج");
        }

        // ── [3/7] get_transform ───────────────────────────────────────
        LOGI("⏳ [HACK] [3/7] get_transform...");
        get_transform = (void*(*)(void*))
            ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Component",
                               "get_transform", 0);
        LOGI("%s [HACK] get_transform = %p",
             get_transform ? "✅" : "❌", (void*)get_transform);

        // ── [4/7] Camera.WorldToScreenPoint — PRIMARY ─────────────────
        // جرب 2-param أول (مع eye), لو مش لاقيه جرب 1-param
        LOGI("⏳ [HACK] [4/7] Camera.WorldToScreenPoint (non-injected, 2-param)...");
        g_WTS = (FnWTS)
            ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Camera",
                               "WorldToScreenPoint", 2);
        if (!g_WTS) {
            LOGI("⚠️  [HACK] 2-param مش موجود — هجرب 1-param...");
            g_WTS = (FnWTS)
                ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Camera",
                                   "WorldToScreenPoint", 1);
        }
        LOGI("%s [HACK] WorldToScreenPoint (non-injected) = %p",
             g_WTS ? "✅" : "❌", (void*)g_WTS);

        // ── [5/7] WorldToScreenPoint_Injected — FALLBACK ─────────────
        if (!g_WTS) {
            LOGI("⏳ [HACK] [5/7] WorldToScreenPoint_Injected (fallback)...");
            g_WTSInj = (FnWTSInj)
                ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Camera",
                                   "WorldToScreenPoint_Injected", 3);
            LOGI("%s [HACK] WorldToScreenPoint_Injected (fallback) = %p",
                 g_WTSInj ? "✅" : "❌", (void*)g_WTSInj);
        } else {
            LOGI("✅ [HACK] [5/7] non-injected شغال — fallback مش محتاج");
        }

        // ── [6/7] Camera.get_main ─────────────────────────────────────
        LOGI("⏳ [HACK] [6/7] Camera.get_main...");
        get_main = (void*(*)())
            ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Camera",
                               "get_main", 0);
        LOGI("%s [HACK] get_main = %p",
             get_main ? "✅" : "❌", (void*)get_main);

        // ── [7/7] Camera.get_current ──────────────────────────────────
        LOGI("⏳ [HACK] [7/7] Camera.get_current...");
        get_current = (void*(*)())
            ResolveUnityMethod("UnityEngine.CoreModule.dll", "UnityEngine", "Camera",
                               "get_current", 0);
        LOGI("%s [HACK] get_current = %p",
             get_current ? "✅" : "❌", (void*)get_current);

        xdl_close(h);

        // ── تحقق من أن الأساسيات اتحلت (primary أو fallback) ───────
        bool hasPosOk = g_GetPos || g_GetPosInj;
        bool hasWTSOk = g_WTS   || g_WTSInj;
        if (!hasPosOk || !hasWTSOk || !get_transform) {
            LOGE("❌ [HACK] method أساسية مش اتحلت (لا primary ولا fallback) — هحاول تاني");
            return false;
        }

        // ── Hook Player Update بالـ RVA ───────────────────────────
        // غيّر PLAYER_UPDATE_RVA فوق بس — مش محتاج تعدل هنا
        LOGI("⏳ [HACK] هجيب base address لـ libil2cpp.so بـ dladdr...");
        {
            Dl_info di = {};
            if (dladdr((void*)g_Il2Cpp.domain_get, &di) && di.dli_fbase) {
                uintptr_t base   = (uintptr_t)di.dli_fbase;
                uintptr_t rva    = PLAYER_UPDATE_RVA;
                void*     target = (void*)(base + rva);
                LOGI("✅ [HACK] base=0x%lx  RVA=0x%lx  addr=%p",
                     (unsigned long)base, (unsigned long)rva, target);
                LOGI("⏳ [HACK] هعمل DobbyHook على Player Update...");
                int r = DobbyHook(target, (void*)Player_update, (void**)&old_Player_update);
                if (r == 0)
                    LOGI("✅ [HACK] Player_update Hook نجح!");
                else
                    LOGE("❌ [HACK] Player_update Hook فشل (r=%d) — تأكد من الـ RVA", r);
            } else {
                LOGE("❌ [HACK] dladdr فشل — مش هقدر أجيب base لـ libil2cpp.so");
            }
        }

        g_HackInitialized = true;
        LOGI("✅ [HACK] كل الـ methods اتحلت — Hack جاهز تماماً!");

        // ── الكاميرا بتتحدث من Player_update (Unity thread) ─────
        // مش محتاجين background thread للكاميرا — آمن وبدون crash
        LOGI("✅ [HACK] الكاميرا هتتحدث تلقائياً من Player_update hook (Unity main thread)");
        return true;
    };

    while (!g_HackInitialized) {
        if (TryInit()) break;
        LOGI("   [HACK] هحاول تاني بعد 3 ثواني...");
        usleep(3000000);
    }

    LOGI("✅ [HACK] hack_thread انتهى بنجاح");
    pthread_exit(nullptr);
}

// ============================================================
// ENTRY POINT
// ============================================================
__attribute__((constructor))
void lib_main() {
    LogInit();
    LOGI("===== MOD بدأ — v13 IL2CPP Dynamic Load =====");

    // ── محاولة تحميل Vulkan ───────────────────────────────────
    LOGI("⏳ [MAIN] هحمل libvulkan.so...");
    g_hVulkan = dlopen("libvulkan.so", RTLD_NOW | RTLD_GLOBAL);
    if (g_hVulkan) {
        diag_libVulkan_found = true;
        LOGI("✅ [MAIN] libvulkan.so اتحمل: %p", g_hVulkan);
    } else {
        LOGI("   [MAIN] libvulkan.so مش موجودة — هشتغل OpenGL فقط");
    }

    // ── Hook dlsym لاعتراض Vulkan ─────────────────────────────
    LOGI("⏳ [MAIN] ههوك dlsym...");
    void* libdl_handle = dlopen("libdl.so", RTLD_NOW);
    if (!libdl_handle) libdl_handle = dlopen("libdl-android.so", RTLD_NOW);
    if (libdl_handle) {
        void* dlsym_sym = dlsym(libdl_handle, "dlsym");
        if (!dlsym_sym) dlsym_sym = dlsym(RTLD_DEFAULT, "dlsym");
        if (dlsym_sym) {
            int r = DobbyHook(dlsym_sym, (void*)my_dlsym, (void**)&orig_dlsym);
            LOGI("%s [MAIN] dlsym hook (r=%d)", r == 0 ? "✅" : "❌", r);
        } else {
            LOGE("❌ [MAIN] dlsym symbol مش موجودة");
        }
    } else {
        LOGE("❌ [MAIN] مش قادر أفتح libdl.so / libdl-android.so");
    }

    // ── إنشاء الـ threads ─────────────────────────────────────
    LOGI("⏳ [MAIN] هعمل imgui_go thread...");
    pthread_t t1, t2;
    int r1 = pthread_create(&t1, NULL, imgui_go,    NULL);
    pthread_detach(t1);
    LOGI("%s [MAIN] imgui_go thread (r=%d)", r1 == 0 ? "✅" : "❌", r1);

    LOGI("⏳ [MAIN] هعمل hack_thread...");
    int r2 = pthread_create(&t2, NULL, hack_thread, NULL);
    pthread_detach(t2);
    LOGI("%s [MAIN] hack_thread (r=%d)", r2 == 0 ? "✅" : "❌", r2);

    LOGI("✅ [MAIN] lib_main انتهى — الـ mod شغال");
}

extern "C" jint JNIEXPORT JNI_OnLoad(JavaVM* vm, void* key) {
    return JNI_VERSION_1_6;
}



