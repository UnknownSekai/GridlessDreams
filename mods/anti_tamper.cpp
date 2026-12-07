#include <stdint.h>

#include "hook.h"
#include "mod.h"

FW_HOOK(FileChecker_TryGetApplicationHashAsync, "Sirius.Security.dll", "Sirius.Security",
        "AndroidApplicationFileChecker", "TryGetApplicationHashAsync", 1);

struct ApplicationHashTask {
    void* source;
    void* signature_hash;
    void* library_hash;
    int64_t token;
};
static_assert(sizeof(ApplicationHashTask) == 32, "UniTask<ApplicationHashEntity> layout");

static ApplicationHashTask hook_try_get_hash(void*, void*, const void*) { return {}; }

static bool resolve() { return hooks_config_get_slot(FileChecker_TryGetApplicationHashAsync.name) != nullptr; }

static bool install() {
    return HookFunction(hooks_config_get_slot(FileChecker_TryGetApplicationHashAsync.name), (void*)hook_try_get_hash,
                        nullptr) == 0;
}

__attribute__((constructor)) static void reg() { register_mod({"AntiTamper", resolve, install}); }
