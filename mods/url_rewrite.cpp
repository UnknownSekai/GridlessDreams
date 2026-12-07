#include "hook.h"
#include "il2cpp.h"
#include "mod.h"

FW_HOOK(UnityWebRequest_SetUrl, "UnityEngine.UnityWebRequestModule.dll", "UnityEngine.Networking",
        "UnityWebRequest", "SetUrl", 1);

typedef int32_t (*SetUrl_t)(void* self, Il2CppString* url, const void* mi);
static SetUrl_t orig_set_url;

static int32_t hook_set_url(void* self, Il2CppString* url, const void* mi) {
    if (il2cpp_string_starts_with(url, "https://")) {
        int32_t len = string_length(url);
        uint16_t* chars = string_chars(url);
        for (int32_t i = 4; i < len - 1; i++) chars[i] = chars[i + 1];
        chars[len - 1] = 0;
        *(int32_t*)((uintptr_t)url + 0x10) = len - 1;
    }
    return orig_set_url(self, url, mi);
}

static bool resolve() {
    orig_set_url = (SetUrl_t)hooks_config_get_orig(UnityWebRequest_SetUrl.name);
    return orig_set_url && hooks_config_get_slot(UnityWebRequest_SetUrl.name);
}

static bool install() {
    return HookFunction(hooks_config_get_slot(UnityWebRequest_SetUrl.name), (void*)hook_set_url, nullptr) == 0;
}

__attribute__((constructor)) static void reg() { register_mod({"UrlRewrite", resolve, install}); }
