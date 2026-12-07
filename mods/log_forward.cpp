#include <stdint.h>

#include <algorithm>
#include <string>

#include "framework.h"
#include "hook.h"
#include "il2cpp.h"
#include "mod.h"
#include "utf16.h"

FW_HOOK(Application_CallLogCallback, "UnityEngine.CoreModule.dll", "UnityEngine", "Application",
        "CallLogCallback", 4);
FW_HOOK(DebugLogHandler_Internal_Log, "UnityEngine.CoreModule.dll", "UnityEngine", "DebugLogHandler",
        "Internal_Log", 4);
FW_HOOK(DebugLogHandler_Internal_LogException, "UnityEngine.CoreModule.dll", "UnityEngine", "DebugLogHandler",
        "Internal_LogException", 2);
FW_METHOD(Application_SetLogCallbackDefined, "UnityEngine.CoreModule.dll", "UnityEngine", "Application",
          "SetLogCallbackDefined", 1);

typedef void (*CallLogCallback_t)(Il2CppString* log, Il2CppString* stack, int32_t type, bool on_main, const void* mi);
typedef void (*InternalLog_t)(int32_t level, int32_t options, Il2CppString* msg, void* obj, const void* mi);
typedef void (*InternalLogException_t)(void* ex, void* obj, const void* mi);
typedef void (*SetLogCallbackDefined_t)(bool defined, const void* mi);

static CallLogCallback_t orig_call_log_callback;
static InternalLog_t orig_internal_log;
static InternalLogException_t orig_internal_log_exception;
static SetLogCallbackDefined_t set_log_callback_defined;

static const char* level_name(int32_t type) {
    static const char* const NAMES[] = {"Error", "Assert", "Warning", "Log", "Exception"};
    return type >= 0 && type < 5 ? NAMES[type] : "?";
}

static void forward(int32_t type, std::string text) {
    FwLogLevel level = type == 2 ? FW_WARNING : (type == 3 ? FW_INFO : FW_ERROR);
    while (!text.empty() && text.back() == '\n') text.pop_back();
    size_t start = 0;
    while (true) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        size_t at = start;
        do {
            size_t n = std::min<size_t>(end - at, 900);
            fw_log(level, "[Unity/%s] %.*s", level_name(type), (int)n, text.data() + at);
            at += n;
        } while (at < end);
        if (end == text.size()) break;
        start = end + 1;
    }
}

static void hook_call_log_callback(Il2CppString* log, Il2CppString* stack, int32_t type, bool on_main,
                                   const void* mi) {
    std::string text = utf16_to_utf8(log);
    if (stack && string_length(stack) > 0) text += "\n" + utf16_to_utf8(stack);
    forward(type, text);
    orig_call_log_callback(log, stack, type, on_main, mi);
}

static void hook_internal_log(int32_t level, int32_t options, Il2CppString* msg, void* obj, const void* mi) {
    forward(level, utf16_to_utf8(msg));
    orig_internal_log(level, options, msg, obj, mi);
}

static void hook_internal_log_exception(void* ex, void* obj, const void* mi) {
    forward(4, "(DebugLogHandler; the exception text comes through CallLogCallback)");
    orig_internal_log_exception(ex, obj, mi);
}

static bool resolve() {
    orig_call_log_callback = (CallLogCallback_t)hooks_config_get_orig(Application_CallLogCallback.name);
    orig_internal_log = (InternalLog_t)hooks_config_get_orig(DebugLogHandler_Internal_Log.name);
    orig_internal_log_exception =
        (InternalLogException_t)hooks_config_get_orig(DebugLogHandler_Internal_LogException.name);
    set_log_callback_defined = (SetLogCallbackDefined_t)fw_method(Application_SetLogCallbackDefined);
    return orig_call_log_callback && orig_internal_log && orig_internal_log_exception;
}

static bool install() {
    bool ok = HookFunction(hooks_config_get_slot(Application_CallLogCallback.name), (void*)hook_call_log_callback,
                           nullptr) == 0;
    ok &= HookFunction(hooks_config_get_slot(DebugLogHandler_Internal_Log.name), (void*)hook_internal_log,
                       nullptr) == 0;
    ok &= HookFunction(hooks_config_get_slot(DebugLogHandler_Internal_LogException.name),
                       (void*)hook_internal_log_exception, nullptr) == 0;
    if (set_log_callback_defined) set_log_callback_defined(true, nullptr);
    return ok;
}

__attribute__((constructor)) static void reg() { register_mod({"LogForward", resolve, install}); }
