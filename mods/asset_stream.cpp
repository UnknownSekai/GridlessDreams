#include <arpa/inet.h>
#include <dirent.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

#include "framework.h"
#include "hook.h"
#include "il2cpp.h"
#include "mod.h"
#include "utf16.h"

FW_HOOK(AddressablesUtility_ToAssetPath, "Sirius.ResourceManagements.dll", "Sirius.ResourceManagements",
        "AddressablesUtility", "ToAssetPath", 1);
FW_METHOD(Application_get_persistentDataPath, "UnityEngine.CoreModule.dll", "UnityEngine", "Application",
          "get_persistentDataPath", 0);

#ifdef __ANDROID__
static constexpr const char* PLATFORM = "Android";
#else
static constexpr const char* PLATFORM = "iOS";
#endif
static constexpr int SERVER_PORT = 39046;
static constexpr size_t CACHE_CAP_BYTES = 4ull * 1024 * 1024 * 1024;

typedef Il2CppString* (*ToAssetPath_t)(void* location, const void* mi);
typedef Il2CppString* (*GetPersistentDataPath_t)(const void* mi);

static ToAssetPath_t orig_to_asset_path;
static GetPersistentDataPath_t get_persistent_data_path;

static std::string g_base_dir;
static std::once_flag g_init_once;

static std::mutex g_cache_mtx;
static std::unordered_set<std::string> g_miss;
struct CacheEntry {
    std::string path;
    size_t size;
};
static std::vector<CacheEntry> g_lru;
static size_t g_lru_bytes = 0;

static bool http_get(const std::string& path, std::string& out) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return false;
    sockaddr_in sa = {};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(SERVER_PORT);
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, (sockaddr*)&sa, sizeof(sa)) != 0) {
        close(fd);
        return false;
    }
    std::string req = "GET " + path + " HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n";
    if (send(fd, req.data(), req.size(), 0) != (ssize_t)req.size()) {
        close(fd);
        return false;
    }
    std::string resp;
    char buf[65536];
    ssize_t n;
    while ((n = recv(fd, buf, sizeof(buf), 0)) > 0) resp.append(buf, n);
    close(fd);
    size_t hdr_end = resp.find("\r\n\r\n");
    if (hdr_end == std::string::npos) return false;
    if (resp.compare(0, 12, "HTTP/1.1 200") != 0 && resp.compare(0, 12, "HTTP/1.0 200") != 0) return false;
    out = resp.substr(hdr_end + 4);
    return !out.empty();
}

static void remove_contents(const std::string& dir) {
    DIR* d = opendir(dir.c_str());
    if (!d) return;
    while (dirent* e = readdir(d)) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        std::string p = dir + "/" + e->d_name;
        struct stat st;
        if (lstat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
            remove_contents(p);
            rmdir(p.c_str());
        } else {
            unlink(p.c_str());
        }
    }
    closedir(d);
}

static void make_parent_dirs(const std::string& path) {
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) return;
    std::string dir = path.substr(0, slash);
    for (size_t i = 1; i < dir.size(); i++)
        if (dir[i] == '/') mkdir(dir.substr(0, i).c_str(), 0755);
    mkdir(dir.c_str(), 0755);
}

static void init_once() {
    std::string p = utf16_to_utf8(get_persistent_data_path(nullptr));
    if (p.empty()) return;
    g_base_dir = p + "/Resources";
    remove_contents(g_base_dir);
    FW_LOGI("[asset_stream] base dir %s (wiped)", g_base_dir.c_str());
}

static void cache_record(const std::string& path, size_t size) {
    std::lock_guard<std::mutex> lk(g_cache_mtx);
    g_lru.push_back({path, size});
    g_lru_bytes += size;
    while (g_lru_bytes > CACHE_CAP_BYTES && g_lru.size() > 1) {
        CacheEntry old = g_lru.front();
        g_lru.erase(g_lru.begin());
        g_lru_bytes -= old.size;
        unlink(old.path.c_str());
    }
}

static void ensure_file(const std::string& rel, const std::string& local_path) {
    {
        std::lock_guard<std::mutex> lk(g_cache_mtx);
        if (g_miss.count(local_path)) return;
    }
    struct stat st;
    if (stat(local_path.c_str(), &st) == 0 && st.st_size > 0) return;

    static const char* const KINDS[] = {"2d-assets", "3d-assets", "cri-assets"};
    std::string body;
    const char* hit_kind = nullptr;
    for (const char* kind : KINDS) {
        if (http_get(std::string("/production/") + kind + "/" + PLATFORM + "/0/" + rel, body)) {
            hit_kind = kind;
            break;
        }
    }
    if (!hit_kind) {
        std::lock_guard<std::mutex> lk(g_cache_mtx);
        g_miss.insert(local_path);
        return;
    }
    make_parent_dirs(local_path);
    FILE* f = fopen(local_path.c_str(), "wb");
    if (!f) {
        FW_LOGE("[asset_stream] open failed %s", local_path.c_str());
        return;
    }
    fwrite(body.data(), 1, body.size(), f);
    fclose(f);
    if (strcmp(hit_kind, "cri-assets") != 0) cache_record(local_path, body.size());
    FW_LOGI("[asset_stream] streamed %s/%s (%zuB)", hit_kind, rel.c_str(), body.size());
}

static Il2CppString* hook_to_asset_path(void* location, const void* mi) {
    Il2CppString* rel = orig_to_asset_path(location, mi);
    std::call_once(g_init_once, init_once);
    if (rel && !g_base_dir.empty()) {
        std::string r = utf16_to_utf8(rel);
        if (!r.empty()) ensure_file(r, g_base_dir + "/" + r);
    }
    return rel;
}

static bool resolve() {
    orig_to_asset_path = (ToAssetPath_t)hooks_config_get_orig(AddressablesUtility_ToAssetPath.name);
    get_persistent_data_path = (GetPersistentDataPath_t)fw_method(Application_get_persistentDataPath);
    return orig_to_asset_path && get_persistent_data_path && hooks_config_get_slot(AddressablesUtility_ToAssetPath.name);
}

static bool install() {
    return HookFunction(hooks_config_get_slot(AddressablesUtility_ToAssetPath.name), (void*)hook_to_asset_path,
                        nullptr) == 0;
}

__attribute__((constructor)) static void reg() { register_mod({"AssetStream", resolve, install}); }
