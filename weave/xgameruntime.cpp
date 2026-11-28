// Implementation of our xgameruntime.dll. See xgameruntime.h.
#include "xgameruntime.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

std::mutex g_log;

void once(const char* what) {
    static std::set<const void*> seen;
    std::lock_guard<std::mutex> lock(g_log);
    if (seen.insert(what).second) {
        std::fprintf(stderr, "[xgameruntime] %s\n", what);
        std::fflush(stderr);
    }
}

std::string text_of(const GUID* g) {
    if (!g) {
        return std::string("null");
    }
    char s[64];
    std::snprintf(s, sizeof(s), "{%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x}",
                  static_cast<unsigned long>(g->Data1), g->Data2, g->Data3, g->Data4[0], g->Data4[1], g->Data4[2],
                  g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
    return std::string(s);
}

constexpr long kNotImplemented = static_cast<long>(0x80004001L);
constexpr long kNoInterface = static_cast<long>(0x80004002L);

// ---- Windows' own runtime -------------------------------------------------------------------------------------
//
// Windows has the runtime itself (System32\xgameruntime.dll). Measured on this PC without the program (a test of its
// own that only starts the runtime and asks for each pair, calling none of their methods): it starts with the
// program's own start values, hands out the runtime's base object and the pairs below, all with methods in Windows'
// library, refuses one of them itself (0x80004005), and no network endpoint was opened. So these are Windows'
// answers, passed through unchanged, the refusal included; the weave adds nothing to them.
const GUID kBaseObject = {0x073b7dcb, 0x1fcf, 0x4030, {0x94, 0xbe, 0xe3, 0xc9, 0xeb, 0x62, 0x34, 0x28}};

struct Pair {
    const char* name;
    GUID provider;
    GUID iid;
};

const Pair kWindowsAnswers[] = {
    {"the runtime's base object", kBaseObject, kBaseObject},
    {"the system interface", {0xe349bd1a, 0xfc20, 0x4e40, {0xb9, 0x9c, 0x41, 0x78, 0xcc, 0x6b, 0x40, 0x9f}},
     {0x1861cf2e, 0xe18b, 0x4834, {0xa9, 0xf5, 0xb4, 0xa4, 0xe6, 0xef, 0xb4, 0xcf}}},
    {"state reporting", {0xaf406016, 0xe850, 0x4aa8, {0xa8, 0x8d, 0x2f, 0x3d, 0xcb, 0x9d, 0xac, 0x7e}},
     {0x0b9d556e, 0xab70, 0x43f4, {0xba, 0xa0, 0x99, 0x99, 0xac, 0x4c, 0xb0, 0x40}}},
    {"one-time initialisation", {0xf4faf4d4, 0x2d04, 0x4fce, {0xb3, 0xe0, 0x47, 0x4a, 0x71, 0x3a, 0x3e, 0x84}},
     {0x41a4e10c, 0x5a7e, 0x41d9, {0x8c, 0x37, 0x37, 0xbd, 0xe6, 0x2a, 0x07, 0xd6}}},
    {"{03f0fe74-...}", {0x03f0fe74, 0xfdd9, 0x4e5c, {0xb6, 0x30, 0xf9, 0x33, 0x9c, 0x47, 0xac, 0xc5}},
     {0x35f07670, 0x706e, 0x4bfb, {0x94, 0x76, 0x09, 0x07, 0x98, 0xc5, 0xeb, 0xf3}}},
    {"{3e241977-...}", {0x3e241977, 0x6237, 0x41e9, {0x85, 0x59, 0x10, 0x2c, 0x2d, 0x99, 0x83, 0xf1}},
     {0xd722b373, 0x8c4d, 0x4692, {0x9e, 0x51, 0xd6, 0xad, 0x9b, 0x37, 0xaa, 0x7d}}},
    {"{973a344e-...}", {0x973a344e, 0x24bf, 0x4d0f, {0x84, 0x57, 0x56, 0xc5, 0x34, 0x89, 0x2b, 0x29}},
     {0x2549f142, 0x6419, 0x4a06, {0x97, 0xb5, 0x93, 0x1a, 0xab, 0x7c, 0x2f, 0x34}}},
};

// Held by ExCorvus's decision (AGENTS.md rule 3): Windows hands this out too, but its methods are about the
// network. It stays refused until decided.
const Pair kHeld[] = {
    {"XNetworking", {0x37e56907, 0x2f10, 0x41e8, {0xb7, 0x2f, 0x36, 0xed, 0xb1, 0x85, 0x33, 0x1a}},
     {0xbf2346b2, 0x39af, 0x4658, {0xb5, 0xea, 0x44, 0x71, 0x3c, 0x7e, 0x83, 0xb3}}},
};

// ---- The user, as Windows answers on an account with no Xbox user ----------------------------------------------
//
// Windows hands out both user interfaces on every account (measured: QueryApiImpl answers 0 with an object, no
// network endpoint opened). They are not passed through, because on the account that runs the weave the answer to
// "add the default user" would be that account's Xbox user (ExCorvus, 2026-11-28: no signing in while testing).
// Measured with Windows' runtime on a second local account that has no Xbox user, with the program's own
// configuration file present: "add the default user silently" is accepted (0), its completion comes, and its
// result is 0x89245106 with no user. The weave gives that same answer the same way: it begins the call on the
// program's own block with Windows' base object, completes it with 0x89245106, and Windows' queue delivers it when
// the program pumps it; the result is read back through Windows. The method offsets are Windows' own (named by its
// texts inside them and the public order). Every other method is logged once and answered "not implemented".
const Pair kUserPair = {"XUser", {0x01acd177, 0x91f9, 0x4763, {0xa3, 0x8e, 0xcc, 0xbb, 0x55, 0xce, 0x32, 0xe0}},
                        {0x01acd177, 0x91f9, 0x4763, {0xa3, 0x8e, 0xcc, 0xbb, 0x55, 0xce, 0x32, 0xe0}}};
const Pair kUserSecondPair = {"XUser, its second interface",
                              {0x01acd177, 0x91f9, 0x4763, {0xa3, 0x8e, 0xcc, 0xbb, 0x55, 0xce, 0x32, 0xe0}},
                              {0xcef4fac0, 0x7676, 0x4a94, {0xa1, 0x19, 0x4c, 0x43, 0xf9, 0xeb, 0x5b, 0x74}}};
constexpr long kNoUserSignedIn = static_cast<long>(0x89245106L);

template <size_t N>
const Pair* find_pair(const Pair (&pairs)[N], const GUID* provider, const GUID* iid) {
    if (!provider || !iid) {
        return nullptr;
    }
    for (const Pair& p : pairs) {
        if (IsEqualGUID(*provider, p.provider) && IsEqualGUID(*iid, p.iid)) {
            return &p;
        }
    }
    return nullptr;
}

HMODULE windows_runtime() {
    static HMODULE module = [] {
        HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        char path[MAX_PATH] = "?";
        if (m) {
            GetModuleFileNameA(m, path, MAX_PATH);
        }
        std::lock_guard<std::mutex> lock(g_log);
        std::fprintf(stderr, "[xgameruntime] Windows' own runtime: %s (%s)\n", m ? "loaded" : "does not load",
                     m ? path : "no module");
        std::fflush(stderr);
        return m;
    }();
    return module;
}

template <typename F>
F windows_function(const char* name) {
    const HMODULE m = windows_runtime();
    return m ? reinterpret_cast<F>(GetProcAddress(m, name)) : nullptr;
}

void log_windows_answer(const char* what, long result) {
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[xgameruntime] %s: Windows' own runtime answered 0x%08lx\n", what,
                 static_cast<unsigned long>(result));
    std::fflush(stderr);
}

void log_once_per_pair(const GUID* provider, const GUID* iid, const char* how) {
    static std::set<std::pair<std::string, std::string>> seen;
    const auto key = std::make_pair(text_of(provider), text_of(iid));
    std::lock_guard<std::mutex> lock(g_log);
    if (seen.insert(key).second) {
        std::fprintf(stderr, "[xgameruntime] QueryApiImpl: provider %s interface %s - %s\n", key.first.c_str(),
                     key.second.c_str(), how);
        std::fflush(stderr);
    }
}

namespace user {

// The runtime's asynchronous block and provider data, as the probe measured them with Windows' base object.
struct AsyncBlock {
    void* queue;
    void* context;
    void(__stdcall* callback)(AsyncBlock*);
    unsigned char internal[sizeof(void*) * 4];
};
struct ProviderData {
    AsyncBlock* async;
    unsigned long long size;
    void* buffer;
    void* context;
};

// Windows' base object methods used here (measured with the probe): +0x38 begin, +0x50 complete, +0x58 read result.
using Begin = long(__stdcall*)(void*, AsyncBlock*, void*, const void*, const char*, void*);
using Complete = void(__stdcall*)(void*, AsyncBlock*, long, unsigned long long);
using Result = long(__stdcall*)(void*, AsyncBlock*, const void*, unsigned long long, void*, unsigned long long*);

const char kIdentity = 0;

void* windows_base() {
    static void* base = [] {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        void* b = nullptr;
        const long hr = f ? f(&kBaseObject, &kBaseObject, &b) : kNoInterface;
        if (hr < 0) {
            b = nullptr;
        }
        return b;
    }();
    return base;
}
void* base_method(std::size_t offset) {
    void* b = windows_base();
    return b ? (*static_cast<void***>(b))[offset / 8] : nullptr;
}

void log_method(const char* which, int offset, const char* how) {
    static std::set<std::pair<std::string, int>> seen;
    std::lock_guard<std::mutex> lock(g_log);
    if (seen.insert(std::make_pair(std::string(which), offset)).second) {
        std::fprintf(stderr, "[xgameruntime] %s, method +0x%x: %s\n", which, offset, how);
        std::fflush(stderr);
    }
}

// The user is the one signed in to Windows on this PC, locally (ExCorvus, 2026-11-28: "the answer needs to be
// 'someone is there' but needs to refer to it being locally logged in"). The Windows console always has its user
// signed in when the program starts; the program adds it silently and does not ask again when that fails. No Xbox
// account is behind this user and nothing of it reaches Windows' Xbox side: it is the Windows account, by its name,
// with a local number. (Windows' own answer on an account with no Xbox user is 0x89245106, no user: measured
// 2026-11-28 on a local account; the weave answers the console's way instead, as decided.)
struct LocalUser {
    unsigned long long magic;
    std::atomic<long> handles;
    unsigned long long local_id;
};
constexpr unsigned long long kLocalUserMagic = 0x726573556c61636full;
LocalUser g_local_user{kLocalUserMagic, {0}, 1};

bool is_local_user(const void* h) {
    return h == &g_local_user;
}

std::string windows_account_name() {
    wchar_t name[256] = {};
    DWORD size = 256;
    if (!GetUserNameW(name, &size)) {
        return "Player";
    }
    char utf8[512] = {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, utf8, sizeof(utf8), nullptr, nullptr);
    return n > 1 ? std::string(utf8) : std::string("Player");
}

long __stdcall provider(int op, const ProviderData* data) {
    if (op == 0) {
        if (const auto complete = reinterpret_cast<Complete>(base_method(0x50))) {
            complete(windows_base(), data->async, 0, 0);
        }
    }
    return 0;
}

long __stdcall query_interface(void*, const GUID*, void** out) {
    if (out) {
        *out = nullptr;
    }
    return kNoInterface;
}
unsigned long __stdcall add_ref(void*) { return 1; }
unsigned long __stdcall release(void*) { return 1; }

// +0x38: add a user (options, block).
long __stdcall add_async(void*, unsigned int options, AsyncBlock* async) {
    const auto begin = reinterpret_cast<Begin>(base_method(0x38));
    const long hr = begin ? begin(windows_base(), async, nullptr, &kIdentity, "XUserAddAsync",
                                  reinterpret_cast<void*>(&provider))
                          : kNotImplemented;
    char how[160];
    std::snprintf(how, sizeof(how),
                  "add a user (options 0x%x) - begun on the program's block with Windows' base object: 0x%08lx, "
                  "completing with success (the local Windows user)",
                  options, static_cast<unsigned long>(hr));
    log_method("XUser", 0x38, how);
    return hr;
}
// +0x40: the result of adding a user (block, user out).
long __stdcall add_result(void*, AsyncBlock* async, void** user) {
    if (user) {
        *user = nullptr;
    }
    const auto result = reinterpret_cast<Result>(base_method(0x58));
    unsigned long long used = 0;
    const long hr = result ? result(windows_base(), async, &kIdentity, 0, nullptr, &used) : kNotImplemented;
    if (hr >= 0 && user) {
        ++g_local_user.handles;
        *user = &g_local_user;
    }
    char how[160];
    std::snprintf(how, sizeof(how),
                  "the result of adding a user - Windows' base object read 0x%08lx; %s",
                  static_cast<unsigned long>(hr), hr >= 0 ? "the local Windows user handed over" : "no user");
    log_method("XUser", 0x40, how);
    return hr;
}

// The local user's own questions (public argument order; the method places measured in Windows' own table).
// +0x18 duplicate (user, user out).
long __stdcall duplicate_user(void*, void* h, void** out) {
    if (!is_local_user(h) || !out) {
        log_method("XUser", 0x18, "duplicate a user - not the local user, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    ++g_local_user.handles;
    *out = h;
    log_method("XUser", 0x18, "duplicate a user - the local user");
    return 0;
}
// +0x20 close (user).
void __stdcall close_user(void*, void* h) {
    if (is_local_user(h)) {
        --g_local_user.handles;
    }
    log_method("XUser", 0x20, "close a user");
}
// +0x28 compare (user, user): 0 when the same.
int __stdcall compare_users(void*, void* a, void* b) {
    log_method("XUser", 0x28, "compare two users");
    return a == b ? 0 : (a < b ? -1 : 1);
}
// +0x30 most users at once (count out).
long __stdcall max_users(void*, unsigned int* count) {
    if (count) {
        *count = 1;
    }
    log_method("XUser", 0x30, "the most users at once - 1 (the local user)");
    return 0;
}
// +0x48 local id (user, id out).
long __stdcall local_id(void*, void* h, unsigned long long* id) {
    if (!is_local_user(h) || !id) {
        log_method("XUser", 0x48, "a user's local number - not the local user, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    *id = g_local_user.local_id;
    log_method("XUser", 0x48, "a user's local number - 1");
    return 0;
}
// +0x50 find by local id (id, user out).
long __stdcall find_by_local_id(void*, unsigned long long id, void** out) {
    if (out) {
        *out = nullptr;
    }
    if (id != g_local_user.local_id || !out) {
        log_method("XUser", 0x50, "find a user by local number - not known, answered no user");
        return kNoUserSignedIn;
    }
    ++g_local_user.handles;
    *out = &g_local_user;
    log_method("XUser", 0x50, "find a user by local number - the local user");
    return 0;
}
// +0x68 guest (user, bool out).
long __stdcall is_guest(void*, void* h, bool* guest) {
    if (!is_local_user(h) || !guest) {
        return static_cast<long>(0x80070057L);
    }
    *guest = false;
    log_method("XUser", 0x68, "is the user a guest - no");
    return 0;
}
// +0x70 state (user, state out): 0 signed in.
long __stdcall user_state(void*, void* h, unsigned int* state) {
    if (!is_local_user(h) || !state) {
        log_method("XUser", 0x70, "a user's state - not the local user, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    *state = 0;
    log_method("XUser", 0x70, "a user's state - signed in (locally)");
    return 0;
}
// +0x58 the user's id (user, id out). The program keeps it (fn 0x5abc960) and treats a failure as an error (fn
// 0x5615f70). A local user has no Xbox id; the weave's choice: a number of its own made from the Windows account's
// security id, the same on every run, with no meaning outside this PC.
unsigned long long local_user_id() {
    static const unsigned long long id = [] {
        unsigned long long h = 0xcbf29ce484222325ull;
        HANDLE token = nullptr;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
            unsigned char buffer[256] = {};
            DWORD size = 0;
            if (GetTokenInformation(token, TokenUser, buffer, sizeof(buffer), &size)) {
                const auto* user = reinterpret_cast<const TOKEN_USER*>(buffer);
                const DWORD length = GetLengthSid(user->User.Sid);
                const auto* bytes = static_cast<const unsigned char*>(user->User.Sid);
                for (DWORD i = 0; i < length; ++i) {
                    h = (h ^ bytes[i]) * 0x100000001b3ull;
                }
            }
            CloseHandle(token);
        }
        return (h & 0x0000ffffffffffffull) | 0x0009000000000000ull;
    }();
    return id;
}
long __stdcall user_id(void*, void* h, unsigned long long* id) {
    if (!is_local_user(h) || !id) {
        log_method("XUser", 0x58, "a user's id - not the local user, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    *id = local_user_id();
    log_method("XUser", 0x58, "a user's id - the local user's own number (from the Windows account, this PC only)");
    return 0;
}
// +0x98 age group (user, group out). The program keeps 1 to 3 and makes anything else 0 (fn 0x3db13a0). Not known
// for a local user: answered 0, unknown (the weave's choice; ExCorvus decides if it should be another).
long __stdcall age_group(void*, void* h, unsigned int* group) {
    if (!is_local_user(h) || !group) {
        return static_cast<long>(0x80070057L);
    }
    *group = 0;
    log_method("XUser", 0x98, "a user's age group - unknown (a local user)");
    return 0;
}
// +0xa0 privilege (user, options, privilege, has out, reasons out). Privileges are the online service's; a local
// user without an Xbox account does not have them and nothing online is allowed (rule 3): has = no, reason 2
// (restricted). Each privilege number asked is written down.
long __stdcall check_privilege(void*, void* h, unsigned int options, unsigned int privilege, bool* has,
                               unsigned int* reason) {
    if (!is_local_user(h) || !has) {
        return static_cast<long>(0x80070057L);
    }
    *has = false;
    if (reason) {
        *reason = 2;
    }
    static std::set<unsigned int> seen;
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    if (seen.insert(privilege).second) {
        std::lock_guard<std::mutex> l(g_log);
        std::fprintf(stderr, "[xgameruntime] XUser, method +0xa0: privilege %u (options 0x%x) - not had (a local user, "
                     "nothing online), reason restricted\n", privilege, options);
        std::fflush(stderr);
    }
    return 0;
}

// Gamertag (user, component, size, text out, used out): the Windows account's name. Windows' first interface
// +0x78 goes to its second interface +0x18 with the same arguments.
long __stdcall gamertag(void*, void* h, unsigned int component, unsigned long long size, char* text,
                        unsigned long long* used) {
    if (!is_local_user(h) || !text || size == 0) {
        log_method("XUser", 0x78, "a user's name - not the local user or no room, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    const std::string name = windows_account_name();
    const std::size_t n = std::min<std::size_t>(name.size(), static_cast<std::size_t>(size - 1));
    std::memcpy(text, name.data(), n);
    text[n] = 0;
    if (used) {
        *used = n + 1;
    }
    char how[128];
    std::snprintf(how, sizeof(how), "a user's name (component %u, room %llu) - the Windows account's name, %zu characters",
                  component, size, n);
    log_method("XUser", 0x78, how);
    return 0;
}

// +0x108: be told when a user changes (queue, context, callback, token out). The program asks once (fn 0x59257e0,
// through fn 0x55dcd58, callback fn 0x2211c80, token at its object +0x550). Windows takes this request whether or
// not anyone is signed in, and calls back only when a user changes: so the weave takes it, gives a token, and keeps
// the callback; no user changes here, so it is never called. "Not implemented" is an answer Windows never gives.
struct ChangeRegistration {
    void* queue;
    void* context;
    void* callback;
};
std::mutex g_changes_lock;
std::vector<ChangeRegistration> g_changes;

long __stdcall register_change(void*, void* queue, void* context, void* callback, unsigned long long* token) {
    if (!callback || !token) {
        log_method("XUser", 0x108, "be told when a user changes - no callback or no token given, answered E_INVALIDARG");
        return static_cast<long>(0x80070057L);
    }
    {
        std::lock_guard<std::mutex> lock(g_changes_lock);
        g_changes.push_back({queue, context, callback});
        *token = g_changes.size();
    }
    log_method("XUser", 0x108, "be told when a user changes - taken, a token given (no user changes, so no call back)");
    return 0;
}
// +0x110: no longer be told (token, wait).
bool __stdcall unregister_change(void*, unsigned long long token, bool) {
    std::lock_guard<std::mutex> lock(g_changes_lock);
    const bool known = token >= 1 && token <= g_changes.size() && g_changes[token - 1].callback;
    if (known) {
        g_changes[token - 1].callback = nullptr;
    }
    log_method("XUser", 0x110, known ? "no longer be told when a user changes - the token's registration ended"
                                     : "no longer be told when a user changes - token not known");
    return known;
}

template <int Offset>
long __stdcall not_measured_first() {
    log_method("XUser", Offset, "not measured with Windows yet, answered 'not implemented'");
    return kNotImplemented;
}
template <int Offset>
long __stdcall not_measured_second() {
    log_method("XUser, its second interface", Offset, "not measured with Windows yet, answered 'not implemented'");
    return kNotImplemented;
}

// Windows' user interface reaches +0x150; the table is given to +0x1f8 so that no method the program might call
// beyond it lands outside the table.
constexpr int kMethods = 64;

template <int I>
struct First {
    static void* get() { return reinterpret_cast<void*>(&not_measured_first<I * 8>); }
};
template <int I>
struct Second {
    static void* get() { return reinterpret_cast<void*>(&not_measured_second<I * 8>); }
};

template <template <int> class Maker, std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = Maker<static_cast<int>(I)>::get()), ...);
}

struct Object {
    void** table;
};

void** first_table() {
    static void* table[kMethods] = {};
    static const bool made = [] {
        fill<First>(table, std::make_index_sequence<kMethods>{});
        table[0] = reinterpret_cast<void*>(&query_interface);
        table[1] = reinterpret_cast<void*>(&add_ref);
        table[2] = reinterpret_cast<void*>(&release);
        table[0x38 / 8] = reinterpret_cast<void*>(&add_async);
        table[0x40 / 8] = reinterpret_cast<void*>(&add_result);
        table[0x108 / 8] = reinterpret_cast<void*>(&register_change);
        table[0x110 / 8] = reinterpret_cast<void*>(&unregister_change);
        table[0x18 / 8] = reinterpret_cast<void*>(&duplicate_user);
        table[0x20 / 8] = reinterpret_cast<void*>(&close_user);
        table[0x28 / 8] = reinterpret_cast<void*>(&compare_users);
        table[0x30 / 8] = reinterpret_cast<void*>(&max_users);
        table[0x48 / 8] = reinterpret_cast<void*>(&local_id);
        table[0x50 / 8] = reinterpret_cast<void*>(&find_by_local_id);
        table[0x68 / 8] = reinterpret_cast<void*>(&is_guest);
        table[0x70 / 8] = reinterpret_cast<void*>(&user_state);
        table[0x78 / 8] = reinterpret_cast<void*>(&gamertag);
        table[0x58 / 8] = reinterpret_cast<void*>(&user_id);
        table[0x98 / 8] = reinterpret_cast<void*>(&age_group);
        table[0xa0 / 8] = reinterpret_cast<void*>(&check_privilege);
        return true;
    }();
    (void)made;
    return table;
}
void** second_table() {
    static void* table[kMethods] = {};
    static const bool made = [] {
        fill<Second>(table, std::make_index_sequence<kMethods>{});
        table[0] = reinterpret_cast<void*>(&query_interface);
        table[1] = reinterpret_cast<void*>(&add_ref);
        table[2] = reinterpret_cast<void*>(&release);
        table[0x18 / 8] = reinterpret_cast<void*>(&gamertag);
        return true;
    }();
    (void)made;
    return table;
}

Object g_first{nullptr};
Object g_second{nullptr};

void* object(bool second) {
    Object& o = second ? g_second : g_first;
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    if (!o.table) {
        o.table = second ? second_table() : first_table();
    }
    return &o;
}

} // namespace user

// On a local Windows account that has no Xbox user (ExCorvus, 2026-11-28: "run all of it on the new user and make
// it give the correct answer (which might be no)"), the user pairs go to Windows' own runtime like the other pairs,
// so Windows itself gives every answer. Only on the account named in WHIWHI_XUSER_ACCOUNT, and only when the
// process really runs as that account: on any other account (an account signed in to Xbox among them) the weave's
// own object above answers, and nothing of the user reaches Windows. Each method's answer is written down.
namespace user_on_windows {

bool on_the_named_account() {
    static const bool yes = [] {
        wchar_t want[256] = {};
        if (!GetEnvironmentVariableW(L"WHIWHI_XUSER_ACCOUNT", want, 256) || !want[0]) {
            return false;
        }
        wchar_t name[256] = {};
        DWORD size = 256;
        if (!GetUserNameW(name, &size)) {
            return false;
        }
        return _wcsicmp(name, want) == 0;
    }();
    return yes;
}

struct Listened {
    void** table;
    void* inner;
    bool second;
};

using U = unsigned long long;
constexpr int kMethods = 64;

template <int I>
U __stdcall listen(Listened* self, U a, U b, U c, U d, U e, U f, U g) {
    using F = U(__stdcall*)(void*, U, U, U, U, U, U, U);
    const F fn = reinterpret_cast<F>((*static_cast<void***>(self->inner))[I]);
    const U r = fn(self->inner, a, b, c, d, e, f, g);
    static std::atomic<int> count{0};
    const int n = ++count;
    if (I > 2 && (n <= 4 || (n & (n - 1)) == 0)) {
        std::lock_guard<std::mutex> lock(g_log);
        std::fprintf(stderr, "[xgameruntime] XUser on Windows%s, method +0x%x call %d: Windows answered 0x%llx\n",
                     self->second ? " (second interface)" : "", I * 8, n, r);
        std::fflush(stderr);
    }
    return r;
}

template <std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = reinterpret_cast<void*>(&listen<static_cast<int>(I)>)), ...);
}

void* wrap(void* inner, bool second) {
    static void* table[kMethods] = {};
    static const bool made = [] {
        fill(table, std::make_index_sequence<kMethods>{});
        return true;
    }();
    (void)made;
    return new Listened{table, inner, second};
}

} // namespace user_on_windows

} // namespace

extern "C" {

long __stdcall InitializeApiImpl(void* a1, void* a2) {
    using F = long(__stdcall*)(void*, void*);
    const auto f = windows_function<F>("InitializeApiImpl");
    const long result = f ? f(a1, a2) : kNotImplemented;
    log_windows_answer("InitializeApiImpl", result);
    return result;
}
long __stdcall InitializeApiImplEx(void* a1, void* a2, void* a3) {
    using F = long(__stdcall*)(void*, void*, void*);
    const auto f = windows_function<F>("InitializeApiImplEx");
    const long result = f ? f(a1, a2, a3) : kNotImplemented;
    log_windows_answer("InitializeApiImplEx", result);
    return result;
}
long __stdcall InitializeApiImplEx2(void* a1, void* a2, void* a3, void* a4) {
    using F = long(__stdcall*)(void*, void*, void*, void*);
    const auto f = windows_function<F>("InitializeApiImplEx2");
    const long result = f ? f(a1, a2, a3, a4) : kNotImplemented;
    log_windows_answer("InitializeApiImplEx2", result);
    return result;
}
// The image passes two identifiers and the output slot (measured at its 161 call sites: rcx and rdx point at
// identifiers in its read-only data, r8 at the caller's output variable). The pairs measured with Windows' runtime
// go to it; the held pairs and every pair not measured yet are logged once and answered E_NOINTERFACE with the output
// left null, so each one is measured before Windows answers it.
long __stdcall QueryApiImpl(const GUID* provider, const GUID* iid, void** out) {
    if (const Pair* p = find_pair(kWindowsAnswers, provider, iid)) {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        if (!f && out) {
            *out = nullptr;
        }
        const long result = f ? f(provider, iid, out) : kNoInterface;
        static std::atomic<int> logged{0};
        if (logged.fetch_add(1) < 32) {
            std::string what = std::string("QueryApiImpl, ") + p->name;
            log_windows_answer(what.c_str(), result);
        }
        return result;
    }
    if (out) {
        *out = nullptr;
    }
    const Pair users[] = {kUserPair, kUserSecondPair};
    if (const Pair* p = find_pair(users, provider, iid)) {
        if (!out) {
            return kNoInterface;
        }
        if (user_on_windows::on_the_named_account()) {
            using F = long(__stdcall*)(const GUID*, const GUID*, void**);
            const auto f = windows_function<F>("QueryApiImpl");
            void* inner = nullptr;
            const long result = f ? f(provider, iid, &inner) : kNoInterface;
            if (result >= 0 && inner) {
                *out = user_on_windows::wrap(inner, p == &users[1]);
            }
            log_once_per_pair(provider, iid,
                              (std::string(p->name) + ": on the named local account - Windows' own runtime answered " +
                               (result >= 0 ? "with its object" : "a failure"))
                                  .c_str());
            return result;
        }
        *out = user::object(p == &users[1]);
        log_once_per_pair(provider, iid,
                          (std::string(p->name) +
                           ": the weave's own object, answering as Windows does on an account with no Xbox user")
                              .c_str());
        return 0;
    }
    if (const Pair* p = find_pair(kHeld, provider, iid)) {
        std::string how = std::string(p->name) + ": held (rule 3, ExCorvus decides), answered E_NOINTERFACE";
        log_once_per_pair(provider, iid, how.c_str());
        return kNoInterface;
    }
    log_once_per_pair(provider, iid, "not measured with Windows' runtime yet, answered E_NOINTERFACE");
    return kNoInterface;
}
long __stdcall UninitializeApiImpl(void* a1) {
    using F = long(__stdcall*)(void*);
    const auto f = windows_function<F>("UninitializeApiImpl");
    const long result = f ? f(a1) : 0;
    log_windows_answer("UninitializeApiImpl", result);
    return result;
}
long __stdcall XErrorReport(void*, void*, void*) {
    once("XErrorReport: logged, answered success (Windows' own error report is not used: it may send a report)");
    return 0;
}

} // extern "C"
