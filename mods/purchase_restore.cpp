#include <stdint.h>

#include "hook.h"
#include "mod.h"

FW_HOOK(PurchaseService_TryRestoreIfNeededAsync, "Sirius.dll", "Sirius.Purchasing", "PurchaseService",
        "TryRestoreIfNeededAsync", 1);

struct RestoreTask {
    void* source;
    bool is_succeeded;
    bool exists_restored_product;
    int16_t token;
};
static_assert(sizeof(RestoreTask) == 16, "UniTask<(bool, bool)> layout");

static RestoreTask hook_try_restore(void*, void*, const void*) { return {nullptr, true, false, 0}; }

static bool resolve() { return hooks_config_get_slot(PurchaseService_TryRestoreIfNeededAsync.name) != nullptr; }

static bool install() {
    return HookFunction(hooks_config_get_slot(PurchaseService_TryRestoreIfNeededAsync.name), (void*)hook_try_restore,
                        nullptr) == 0;
}

__attribute__((constructor)) static void reg() { register_mod({"PurchaseRestore", resolve, install}); }
