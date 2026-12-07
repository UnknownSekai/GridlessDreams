#include "hook.h"
#include "il2cpp.h"
#include "mod.h"

FW_HOOK(NotificationStatus_GetNotificationStatusEnable, "Sirius.Notification.dll", "Sirius.Notification",
        "NotificationStatus", "GetNotificationStatusEnable", 1);
FW_HOOK(Application_get_identifier, "UnityEngine.CoreModule.dll", "UnityEngine", "Application", "get_identifier", 0);

constexpr char kGamePackage[] = "com.kms.worlddaistar";

typedef bool (*GetNotificationStatusEnable_t)(Il2CppString* channel_id, const void* mi);
typedef Il2CppString* (*GetIdentifier_t)(const void* mi);

static GetNotificationStatusEnable_t orig_get_status;
static GetIdentifier_t orig_get_identifier;
static thread_local bool t_game_package;

static bool hook_get_status(Il2CppString* channel_id, const void* mi) {
    t_game_package = true;
    bool enabled = orig_get_status(channel_id, mi);
    t_game_package = false;
    return enabled;
}

static Il2CppString* hook_get_identifier(const void* mi) {
    if (t_game_package && il2cpp_string_new) return il2cpp_string_new(kGamePackage);
    return orig_get_identifier(mi);
}

static bool resolve() {
    orig_get_status = (GetNotificationStatusEnable_t)hooks_config_get_orig(
        NotificationStatus_GetNotificationStatusEnable.name);
    orig_get_identifier = (GetIdentifier_t)hooks_config_get_orig(Application_get_identifier.name);
    return orig_get_status && orig_get_identifier;
}

static bool install() {
    bool ok = HookFunction(hooks_config_get_slot(NotificationStatus_GetNotificationStatusEnable.name),
                           (void*)hook_get_status, nullptr) == 0;
    ok &= HookFunction(hooks_config_get_slot(Application_get_identifier.name), (void*)hook_get_identifier,
                       nullptr) == 0;
    return ok;
}

__attribute__((constructor)) static void reg() { register_mod({"JavaPackage", resolve, install}); }
