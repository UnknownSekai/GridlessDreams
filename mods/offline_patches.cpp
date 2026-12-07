#include <stddef.h>
#include <stdint.h>

#include "hook.h"
#include "mod.h"

FW_HOOK(Application_get_internetReachability, "UnityEngine.CoreModule.dll", "UnityEngine", "Application",
        "get_internetReachability", 0);
FW_HOOK(Downloader_DownloadAssetsAsync, "Sirius.ResourceManagements.dll", "Sirius.ResourceManagements",
        "AddressablesRemoteAssetsDownloader", "DownloadAssetsAsync", 7);
FW_HOOK(Downloader_DownloadAssetsAsBackgroundAsync, "Sirius.ResourceManagements.dll", "Sirius.ResourceManagements",
        "AddressablesRemoteAssetsDownloader", "DownloadAssetsAsBackgroundAsync", 3);

constexpr int32_t kReachableViaLocalAreaNetwork = 2;

struct UniTask {
    void* source;
    int64_t token;
};
static_assert(sizeof(UniTask) == 16, "UniTask layout");

static int32_t hook_reachability(const void*) { return kReachableViaLocalAreaNetwork; }

static UniTask hook_download_assets(void*, void*, int64_t, void*, void*, bool, bool, bool, const void*) { return {}; }

static void hook_download_background(void*, void*, int64_t, void*, const void*) {}

static const FwHookDecl* const kHooks[] = {
    &Application_get_internetReachability,
    &Downloader_DownloadAssetsAsync,
    &Downloader_DownloadAssetsAsBackgroundAsync,
};

static void* const kReplacements[] = {
    (void*)hook_reachability,
    (void*)hook_download_assets,
    (void*)hook_download_background,
};

static bool resolve() {
    for (const FwHookDecl* decl : kHooks)
        if (!hooks_config_get_slot(decl->name)) return false;
    return true;
}

static bool install() {
    bool ok = true;
    for (size_t i = 0; i < sizeof kHooks / sizeof kHooks[0]; i++)
        ok &= HookFunction(hooks_config_get_slot(kHooks[i]->name), kReplacements[i], nullptr) == 0;
    return ok;
}

__attribute__((constructor)) static void reg() { register_mod({"OfflinePatches", resolve, install}); }
