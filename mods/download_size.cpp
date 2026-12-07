#include <stdint.h>

#include "hook.h"
#include "mod.h"

FW_HOOK(Downloader_GetDownloadSizeAsync, "Sirius.ResourceManagements.dll", "Sirius.ResourceManagements",
        "AddressablesRemoteAssetsDownloader", "GetDownloadSizeAsync", 2);

struct DownloadSizeTask {
    void* source;
    int64_t size;
    void* locations;
    int16_t token;
};
static_assert(sizeof(DownloadSizeTask) == 32, "UniTask<(long, List)> layout");

static DownloadSizeTask hook_get_download_size(void*, void*, void*, const void*) { return {}; }

static bool resolve() { return hooks_config_get_slot(Downloader_GetDownloadSizeAsync.name) != nullptr; }

static bool install() {
    return HookFunction(hooks_config_get_slot(Downloader_GetDownloadSizeAsync.name),
                        (void*)hook_get_download_size, nullptr) == 0;
}

__attribute__((constructor)) static void reg() { register_mod({"DownloadSize", resolve, install}); }
