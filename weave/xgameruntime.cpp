// Implementation of our xgameruntime.dll. See xgameruntime.h.
#include "xgameruntime.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <appmodel.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdint>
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
constexpr long kNotYet = static_cast<long>(0x8000000AL);  // E_PENDING: the data needed is not yet there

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
    {"the package interface", {0xaf406016, 0xe850, 0x4aa8, {0xa8, 0x8d, 0x2f, 0x3d, 0xcb, 0x9d, 0xac, 0x7e}},
     {0x0b9d556e, 0xab70, 0x43f4, {0xba, 0xa0, 0x99, 0x99, 0xac, 0x4c, 0xb0, 0x40}}},
    {"the display mode interface {03f0fe74-...}", {0x03f0fe74, 0xfdd9, 0x4e5c, {0xb6, 0x30, 0xf9, 0x33, 0x9c, 0x47, 0xac, 0xc5}},
     {0x35f07670, 0x706e, 0x4bfb, {0x94, 0x76, 0x09, 0x07, 0x98, 0xc5, 0xeb, 0xf3}}},
    {"the speech interface {3e241977-...}", {0x3e241977, 0x6237, 0x41e9, {0x85, 0x59, 0x10, 0x2c, 0x2d, 0x99, 0x83, 0xf1}},
     {0xd722b373, 0x8c4d, 0x4692, {0x9e, 0x51, 0xd6, 0xad, 0x9b, 0x37, 0xaa, 0x7d}}},
};

// The program's network part (its own name: XNetworking). Answered further down, in `network`.
const Pair kNetworkPair = {"XNetworking", {0x37e56907, 0x2f10, 0x41e8, {0xb7, 0x2f, 0x36, 0xed, 0xb1, 0x85, 0x33, 0x1a}},
                           {0xbf2346b2, 0x39af, 0x4658, {0xb5, 0xea, 0x44, 0x71, 0x3c, 0x7e, 0x83, 0xb3}}};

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
// The player (ExCorvus, 2026-11-29: "it is about the player"). On the Windows console a title is started by a
// person who holds a controller and presses A: an ordinary player who may play. Until this day the weave's local
// user was a player who may NOT - age unknown, every privilege refused as restricted - which was the weave's own
// choice, never decided, and the program's last questions before its user-interface fault were exactly these. Now
// the local user is an ordinary adult who may. Nothing online follows from it: the network stays refused (rule 3)
// at its own border. WHIWHI_PLAYER_MAY_NOT=1 gives the earlier answers again, to compare the two on one build.
bool player_may() {
    static const bool may = [] {
        char v[8] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_PLAYER_MAY_NOT", v, sizeof(v));
        const bool not_ = n > 0 && n < sizeof(v) && v[0] == '1';
        std::lock_guard<std::mutex> l(g_log);
        std::fprintf(stderr, "[xgameruntime] the local player: %s\n",
                     not_ ? "one who may not (age unknown, every privilege refused; WHIWHI_PLAYER_MAY_NOT=1)"
                          : "an ordinary adult who may (age group adult, privileges had)");
        std::fflush(stderr);
        return !not_;
    }();
    return may;
}
// +0x98 age group (user, group out). The program keeps 1 to 3 and makes anything else 0 (fn 0x3db13a0); by the
// public list 3 is an adult.
long __stdcall age_group(void*, void* h, unsigned int* group) {
    if (!is_local_user(h) || !group) {
        return static_cast<long>(0x80070057L);
    }
    const bool may = player_may();
    *group = may ? 3 : 0;
    log_method("XUser", 0x98, may ? "a user's age group - adult (the local player)"
                                  : "a user's age group - unknown (a local user)");
    return 0;
}
// +0xa0 privilege (user, options, privilege, has out, reasons out): has = yes, reason 0 (none by the public list).
// Each privilege number asked is written down.
long __stdcall check_privilege(void*, void* h, unsigned int options, unsigned int privilege, bool* has,
                               unsigned int* reason) {
    if (!is_local_user(h) || !has) {
        return static_cast<long>(0x80070057L);
    }
    const bool may = player_may();
    *has = may;
    if (reason) {
        *reason = may ? 0 : 2;
    }
    static std::set<unsigned int> seen;
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    if (seen.insert(privilege).second) {
        std::lock_guard<std::mutex> l(g_log);
        std::fprintf(stderr, "[xgameruntime] XUser, method +0xa0: privilege %u (options 0x%x) - %s\n", privilege,
                     options, may ? "had (the local player, an ordinary adult)"
                                  : "not had (a local user, nothing online), reason restricted");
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

// ---- Saves, kept where the Windows console keeps them: on the title's own small drive -----------------------------
//
// The program asks for the save interface (provider {704c3f58-...}, interface {1bfff3af-...}) right after the user.
// Windows hands that object out (measured with a probe that only asked for it), and names its methods by its own
// texts ('GameSaveImpl::XGameSave...'); the places without a text follow the public order between them. Windows'
// save service needs an Xbox user and keeps saves in the cloud, so it is not used (ExCorvus, 2026-11-28): the weave
// keeps the saves itself, as the Windows console does on its own disk, on the T: drive (ExCorvus: "it's the T:
// partition"), in users\<the local user's number>\saves\<the program's save configuration>\<container>\<piece>.
// WHIWHI_SAVE_ROOT names another place, for anyone who wants one. The program's bytes go into the files and come
// back out unchanged; the weave does not read them. Asynchronous calls finish through Windows' own base object,
// the same way as adding the user. Every method not answered here is logged once and answered "not implemented".
namespace save {

using user::AsyncBlock;
using user::ProviderData;

constexpr long kInvalidContainerName = static_cast<long>(0x80830001L);  // the program checks for this one
// Public names; their numbers are not measured (Windows' library holds 0x80830007 among its constants, 0x80830008
// not): logged where they are given.
constexpr long kBufferTooSmall = static_cast<long>(0x80830007L);
constexpr long kBlobNotFound = static_cast<long>(0x80830008L);
constexpr long kInvalidArg = static_cast<long>(0x80070057L);

std::mutex g_files;

void log_method(int offset, const char* how) { user::log_method("XGameSave", offset, how); }

void log_each(const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[xgameruntime] XGameSave: %s\n", text);
    std::fflush(stderr);
}

std::wstring widen(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}
std::string narrow(const std::wstring& w) {
    if (w.empty()) {
        return std::string();
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr);
    return s;
}

// A name as a file name: lower-case letters, digits, '.', '-' and '_' stay; every other byte (upper-case letters
// too, because the drive does not tell cases apart) is written as %XX.
std::wstring file_name(const std::string& name) {
    std::wstring out;
    for (unsigned char c : name) {
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || (c == '.' && !out.empty())) {
            out.push_back(static_cast<wchar_t>(c));
        } else {
            wchar_t hex[4];
            std::swprintf(hex, 4, L"%%%02X", c);
            out += hex;
        }
    }
    return out;
}
std::string name_of_file(const std::wstring& file) {
    std::string out;
    for (std::size_t i = 0; i < file.size(); ++i) {
        if (file[i] == L'%' && i + 2 < file.size()) {
            out.push_back(static_cast<char>(std::wcstoul(file.substr(i + 1, 2).c_str(), nullptr, 16)));
            i += 2;
        } else {
            out.push_back(static_cast<char>(file[i]));
        }
    }
    return out;
}

std::wstring root() {
    static const std::wstring r = [] {
        wchar_t v[MAX_PATH] = {};
        std::wstring w = (GetEnvironmentVariableW(L"WHIWHI_SAVE_ROOT", v, MAX_PATH) && v[0]) ? std::wstring(v)
                                                                                              : std::wstring(L"T:\\");
        if (w.back() != L'\\') {
            w.push_back(L'\\');
        }
        return w;
    }();
    return r;
}

void make_folders(const std::wstring& path) {
    for (std::size_t i = 3; i < path.size(); ++i) {
        if (path[i] == L'\\') {
            CreateDirectoryW(path.substr(0, i).c_str(), nullptr);
        }
    }
    CreateDirectoryW(path.c_str(), nullptr);
}

constexpr unsigned long long kProviderMagic = 0x766f725065766153ull;
constexpr unsigned long long kContainerMagic = 0x746e6f4365766153ull;
constexpr unsigned long long kUpdateMagic = 0x6470555f65766153ull;

struct Provider {
    unsigned long long magic;
    std::wstring folder;  // ends with '\'
};
struct Container {
    unsigned long long magic;
    Provider* provider;
    std::string name;
    std::wstring folder;  // ends with '\'
};
struct Update {
    unsigned long long magic;
    Container* container;
    std::string display;
    std::vector<std::pair<std::string, std::vector<unsigned char>>> writes;
    std::vector<std::string> deletes;
};

Provider* as_provider(void* h) {
    auto* p = static_cast<Provider*>(h);
    return p && p->magic == kProviderMagic ? p : nullptr;
}
Container* as_container(void* h) {
    auto* c = static_cast<Container*>(h);
    return c && c->magic == kContainerMagic ? c : nullptr;
}
Update* as_update(void* h) {
    auto* u = static_cast<Update*>(h);
    return u && u->magic == kUpdateMagic ? u : nullptr;
}

// The save drive's own name (ExCorvus, 2026-11-29: "the T: drive is called \"Player\""). The box that carries the
// drive's name is the drive itself: its pieces lie at the drive's root, not in a folder inside it. The name is the
// one Windows gives for the drive, so nothing about it is written into the weave; a drive without a name has no
// such box. Every other box is a folder in the provider's folder, as before.
const std::string& drive_name() {
    static const std::string name = [] {
        wchar_t volume[MAX_PATH] = {};
        wchar_t label[MAX_PATH] = {};
        std::string n;
        if (GetVolumePathNameW(root().c_str(), volume, MAX_PATH) &&
            GetVolumeInformationW(volume, label, MAX_PATH, nullptr, nullptr, nullptr, nullptr, 0)) {
            n = narrow(label);
        }
        log_each("the save drive %s is called '%s'%s", narrow(root()).c_str(), n.c_str(),
                 n.empty() ? " - no box is the drive itself" : " - the box of that name is the drive itself");
        return n;
    }();
    return name;
}
bool is_the_drive(const std::string& name) {
    return !drive_name().empty() && _stricmp(drive_name().c_str(), name.c_str()) == 0;
}

std::wstring container_folder(const Provider* p, const std::string& name) {
    if (is_the_drive(name)) {
        return root();
    }
    return p->folder + L"c_" + file_name(name) + L"\\";
}

long open_provider(void* user_handle, const char* configuration, void** out) {
    if (!out || !user::is_local_user(user_handle)) {
        return kInvalidArg;
    }
    char number[32];
    std::snprintf(number, sizeof(number), "%016llx", user::local_user_id());
    auto* p = new Provider{kProviderMagic,
                           root() + L"users\\" + widen(number) + L"\\saves\\" +
                               file_name(configuration ? configuration : "") + L"\\"};
    {
        std::lock_guard<std::mutex> lock(g_files);
        make_folders(p->folder.substr(0, p->folder.size() - 1));
    }
    *out = p;
    log_each("save provider opened for the local user, folder %s", narrow(p->folder).c_str());
    return 0;
}

struct Piece {
    std::string name;
    unsigned long long size;
};
std::vector<Piece> pieces_of(const std::wstring& folder) {
    std::vector<Piece> out;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((folder + L"b_*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) {
        return out;
    }
    do {
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            out.push_back({name_of_file(std::wstring(f.cFileName).substr(2)),
                           (static_cast<unsigned long long>(f.nFileSizeHigh) << 32) | f.nFileSizeLow});
        }
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return out;
}

bool read_file(const std::wstring& path, std::vector<unsigned char>& bytes) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(h, &size);
    bytes.resize(static_cast<std::size_t>(size.QuadPart));
    DWORD got = 0;
    const bool ok = bytes.empty() || (ReadFile(h, bytes.data(), static_cast<DWORD>(bytes.size()), &got, nullptr) &&
                                      got == bytes.size());
    CloseHandle(h);
    return ok;
}
bool write_file(const std::wstring& path, const unsigned char* data, std::size_t size) {
    const std::wstring part = path + L".part";
    HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD put = 0;
    bool ok = size == 0 || (WriteFile(h, data, static_cast<DWORD>(size), &put, nullptr) && put == size);
    ok = FlushFileBuffers(h) && ok;
    CloseHandle(h);
    return ok && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

// The public container description and blob description.
struct ContainerInfo {
    const char* name;
    const char* display_name;
    unsigned int blob_count;
    unsigned long long total_size;
    long long last_modified;  // seconds since 1970
    bool needs_sync;
};
using ContainerCallback = bool(__stdcall*)(const ContainerInfo*, void*);
struct BlobInfo {
    const char* name;
    unsigned int size;
};
using BlobCallback = bool(__stdcall*)(const BlobInfo*, void*);
struct Blob {
    BlobInfo info;
    unsigned char* data;
};

// Lists the containers whose names start with the prefix (all when null) and hands each to the callback.
long list_containers(Provider* p, const char* name_exact, const char* prefix, void* context, ContainerCallback cb) {
    if (!p || !cb) {
        return kInvalidArg;
    }
    struct Found {
        std::string name;
        std::string display;
        unsigned int count;
        unsigned long long total;
        long long modified;
    };
    std::vector<Found> found;
    {
        std::lock_guard<std::mutex> lock(g_files);
        // The box that is the drive itself: there as long as the drive is.
        const std::string& drive = drive_name();
        WIN32_FILE_ATTRIBUTE_DATA at{};
        if (!drive.empty() && (!name_exact || is_the_drive(name_exact)) &&
            (!prefix || _strnicmp(drive.c_str(), prefix, std::strlen(prefix)) == 0) &&
            GetFileAttributesExW(root().c_str(), GetFileExInfoStandard, &at)) {
            Found x{name_exact ? std::string(name_exact) : drive, std::string(), 0, 0, 0};
            for (const Piece& piece : pieces_of(root())) {
                ++x.count;
                x.total += piece.size;
            }
            std::vector<unsigned char> display;
            if (read_file(root() + L"display", display)) {
                x.display.assign(display.begin(), display.end());
            }
            const unsigned long long t =
                (static_cast<unsigned long long>(at.ftLastWriteTime.dwHighDateTime) << 32) |
                at.ftLastWriteTime.dwLowDateTime;
            x.modified = static_cast<long long>(t / 10000000ull) - 11644473600ll;
            found.push_back(x);
        }
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW((p->folder + L"c_*").c_str(), &f);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    continue;
                }
                const std::string name = name_of_file(std::wstring(f.cFileName).substr(2));
                if (is_the_drive(name)) {
                    continue;
                }
                if (name_exact && name != name_exact) {
                    continue;
                }
                if (prefix && name.compare(0, std::strlen(prefix), prefix) != 0) {
                    continue;
                }
                const std::wstring folder = p->folder + f.cFileName + L"\\";
                Found x{name, std::string(), 0, 0, 0};
                for (const Piece& piece : pieces_of(folder)) {
                    ++x.count;
                    x.total += piece.size;
                }
                std::vector<unsigned char> display;
                if (read_file(folder + L"display", display)) {
                    x.display.assign(display.begin(), display.end());
                }
                const unsigned long long t =
                    (static_cast<unsigned long long>(f.ftLastWriteTime.dwHighDateTime) << 32) |
                    f.ftLastWriteTime.dwLowDateTime;
                x.modified = static_cast<long long>(t / 10000000ull) - 11644473600ll;
                found.push_back(x);
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    for (const Found& x : found) {
        const ContainerInfo info{x.name.c_str(), x.display.c_str(), x.count, x.total, x.modified, false};
        if (!cb(&info, context)) {
            break;
        }
    }
    return static_cast<long>(found.size());
}

long list_blobs(Container* c, const char* prefix, void* context, BlobCallback cb) {
    if (!c || !cb) {
        return -1;
    }
    std::vector<Piece> found;
    {
        std::lock_guard<std::mutex> lock(g_files);
        for (const Piece& piece : pieces_of(c->folder)) {
            if (!prefix || piece.name.compare(0, std::strlen(prefix), prefix) == 0) {
                found.push_back(piece);
            }
        }
    }
    for (const Piece& piece : found) {
        const BlobInfo info{piece.name.c_str(), static_cast<unsigned int>(piece.size)};
        if (!cb(&info, context)) {
            break;
        }
    }
    return static_cast<long>(found.size());
}

// Reads the named pieces (all when none are named) into one block laid out as the public blob array followed by
// the names and the bytes; the pointers are set when the block is placed in the program's buffer.
struct ReadOut {
    std::vector<std::pair<std::string, std::vector<unsigned char>>> pieces;
    std::size_t size() const {
        std::size_t n = pieces.size() * sizeof(Blob);
        for (const auto& p : pieces) {
            n += p.first.size() + 1 + p.second.size();
        }
        return n;
    }
    unsigned int place(void* buffer) const {
        auto* blobs = static_cast<Blob*>(buffer);
        auto* at = static_cast<unsigned char*>(buffer) + pieces.size() * sizeof(Blob);
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            std::memcpy(at, pieces[i].first.c_str(), pieces[i].first.size() + 1);
            blobs[i].info.name = reinterpret_cast<const char*>(at);
            at += pieces[i].first.size() + 1;
            if (!pieces[i].second.empty()) {
                std::memcpy(at, pieces[i].second.data(), pieces[i].second.size());
            }
            blobs[i].info.size = static_cast<unsigned int>(pieces[i].second.size());
            blobs[i].data = at;
            at += pieces[i].second.size();
        }
        return static_cast<unsigned int>(pieces.size());
    }
};
long read_pieces(Container* c, const char* const* names, unsigned int count, ReadOut& out) {
    if (!c) {
        return kInvalidArg;
    }
    std::lock_guard<std::mutex> lock(g_files);
    std::vector<std::string> wanted;
    if (names && count) {
        for (unsigned int i = 0; i < count; ++i) {
            wanted.push_back(names[i] ? names[i] : "");
        }
    } else {
        for (const Piece& piece : pieces_of(c->folder)) {
            wanted.push_back(piece.name);
        }
    }
    for (const std::string& name : wanted) {
        std::vector<unsigned char> bytes;
        if (!read_file(c->folder + L"b_" + file_name(name), bytes)) {
            log_each("read: container '%s' has no piece '%s' - answered 0x%08lx (blob not found; the number is the "
                     "public one, not measured)", c->name.c_str(), name.c_str(), static_cast<unsigned long>(kBlobNotFound));
            return kBlobNotFound;
        }
        out.pieces.emplace_back(name, std::move(bytes));
    }
    return 0;
}

long submit(Update* u) {
    if (!u) {
        return kInvalidArg;
    }
    Container* c = u->container;
    std::lock_guard<std::mutex> lock(g_files);
    make_folders(c->folder.substr(0, c->folder.size() - 1));
    unsigned long long bytes = 0;
    for (const auto& w : u->writes) {
        if (!write_file(c->folder + L"b_" + file_name(w.first), w.second.data(), w.second.size())) {
            log_each("update of container '%s': writing piece '%s' failed (Windows error %lu)", c->name.c_str(),
                     w.first.c_str(), GetLastError());
            return HRESULT_FROM_WIN32(GetLastError());
        }
        bytes += w.second.size();
    }
    for (const std::string& d : u->deletes) {
        DeleteFileW((c->folder + L"b_" + file_name(d)).c_str());
    }
    if (!u->display.empty()) {
        write_file(c->folder + L"display", reinterpret_cast<const unsigned char*>(u->display.data()),
                   u->display.size());
    }
    log_each("update of container '%s' written: %zu piece(s), %llu bytes; %zu piece(s) deleted", c->name.c_str(),
             u->writes.size(), bytes, u->deletes.size());
    return 0;
}

long delete_container(Provider* p, const char* name) {
    if (!p) {
        return kInvalidArg;
    }
    if (!name || !*name) {
        return kInvalidContainerName;
    }
    std::lock_guard<std::mutex> lock(g_files);
    // Only the box's own pieces and its display name go: the box that is the drive itself shares the drive's root
    // with the program's other files.
    const std::wstring folder = container_folder(p, name);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((folder + L"b_*").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                DeleteFileW((folder + f.cFileName).c_str());
            }
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    DeleteFileW((folder + L"display").c_str());
    if (!is_the_drive(name)) {
        RemoveDirectoryW(folder.substr(0, folder.size() - 1).c_str());
    }
    log_each("container '%s' deleted", name);
    return 0;
}

// ---- asynchronous calls: the work is done at once (the files are on this PC), and the call is begun and finished
// on the program's own block through Windows' base object, so the program's queue delivers it.
struct Job {
    long result;
    std::size_t size;              // bytes the result read hands over
    std::vector<unsigned char> raw;  // a plain result (a handle, a number)
    ReadOut read;                  // or read pieces
    bool is_read;
};
const char kIdentity = 0;

long __stdcall job_provider(int op, const ProviderData* data) {
    auto* job = static_cast<Job*>(data->context);
    if (op == 0) {
        if (const auto complete = reinterpret_cast<user::Complete>(user::base_method(0x50))) {
            complete(user::windows_base(), data->async, job->result, job->result >= 0 ? job->size : 0);
        }
    } else if (op == 2 && data->buffer) {
        if (job->is_read) {
            job->read.place(data->buffer);
        } else if (!job->raw.empty()) {
            std::memcpy(data->buffer, job->raw.data(), job->raw.size());
        }
    } else if (op == 4) {
        delete job;
    }
    return 0;
}
long begin_job(AsyncBlock* async, Job* job, const char* name) {
    const auto begin = reinterpret_cast<user::Begin>(user::base_method(0x38));
    if (!begin || !async) {
        delete job;
        return async ? kNotImplemented : kInvalidArg;
    }
    const long hr = begin(user::windows_base(), async, job, &kIdentity, name, reinterpret_cast<void*>(&job_provider));
    if (hr < 0) {
        delete job;
    }
    return hr;
}
long read_job(AsyncBlock* async, std::size_t size, void* buffer, unsigned long long* used) {
    const auto result = reinterpret_cast<user::Result>(user::base_method(0x58));
    return result ? result(user::windows_base(), async, &kIdentity, size, buffer, used) : kNotImplemented;
}
Job* plain_job(long result, const void* value, std::size_t size) {
    auto* job = new Job{result, size, {}, {}, false};
    if (value && size) {
        job->raw.assign(static_cast<const unsigned char*>(value), static_cast<const unsigned char*>(value) + size);
    }
    return job;
}

// ---- the methods, at Windows' own places
long __stdcall init_provider(void*, void* user_handle, const char* configuration, bool, void** out) {
    const long hr = open_provider(user_handle, configuration, out);
    log_method(0x18, "open a save provider");
    return hr;
}
long __stdcall init_provider_async(void*, void* user_handle, const char* configuration, bool, AsyncBlock* async) {
    void* p = nullptr;
    const long hr = open_provider(user_handle, configuration, &p);
    log_method(0x20, "open a save provider, asynchronously - begun on the program's block with Windows' base object");
    return begin_job(async, plain_job(hr, &p, sizeof(p)), "XGameSaveInitializeProviderAsync");
}
long __stdcall init_provider_result(void*, AsyncBlock* async, void** out) {
    void* p = nullptr;
    unsigned long long used = 0;
    const long hr = read_job(async, sizeof(p), &p, &used);
    if (out) {
        *out = hr >= 0 ? p : nullptr;
    }
    log_method(0x28, "the opened save provider - read through Windows' base object");
    return hr;
}
void __stdcall close_provider(void*, void* h) {
    if (Provider* p = as_provider(h)) {
        p->magic = 0;
        delete p;
    }
    log_method(0x30, "close a save provider");
}
long long free_bytes(Provider* p) {
    ULARGE_INTEGER free{};
    GetDiskFreeSpaceExW(p->folder.c_str(), &free, nullptr, nullptr);
    return static_cast<long long>(free.QuadPart);
}
long __stdcall quota(void*, void* h, long long* remaining) {
    Provider* p = as_provider(h);
    if (!p || !remaining) {
        return kInvalidArg;
    }
    *remaining = free_bytes(p);
    log_method(0x38, "room left for saves - the free space of the save drive");
    return 0;
}
long __stdcall quota_async(void*, void* h, AsyncBlock* async) {
    Provider* p = as_provider(h);
    long long remaining = p ? free_bytes(p) : 0;
    log_method(0x40, "room left for saves, asynchronously - the free space of the save drive");
    return begin_job(async, plain_job(p ? 0 : kInvalidArg, &remaining, sizeof(remaining)),
                     "XGameSaveGetRemainingQuotaAsync");
}
long __stdcall quota_result(void*, AsyncBlock* async, long long* remaining) {
    long long r = 0;
    unsigned long long used = 0;
    const long hr = read_job(async, sizeof(r), &r, &used);
    if (remaining) {
        *remaining = hr >= 0 ? r : 0;
    }
    log_method(0x48, "room left for saves - read through Windows' base object");
    return hr;
}
long __stdcall delete_sync(void*, void* h, const char* name) {
    log_method(0x50, "delete a container");
    return delete_container(as_provider(h), name);
}
long __stdcall delete_async(void*, void* h, const char* name, AsyncBlock* async) {
    log_method(0x58, "delete a container, asynchronously");
    return begin_job(async, plain_job(delete_container(as_provider(h), name), nullptr, 0),
                     "XGameSaveDeleteContainerAsync");
}
long __stdcall delete_result(void*, AsyncBlock* async) {
    unsigned long long used = 0;
    log_method(0x60, "deleting a container - its result read through Windows' base object");
    return read_job(async, 0, nullptr, &used);
}
long __stdcall container_info(void*, void* h, const char* name, void* context, ContainerCallback cb) {
    const long n = list_containers(as_provider(h), name ? name : "", nullptr, context, cb);
    log_each("container '%s' asked for - %s", name ? name : "", n > 0 ? "there" : n == 0 ? "not there (no call back)"
                                                                                       : "bad arguments");
    log_method(0x68, "a container's description");
    return n < 0 ? n : 0;
}
long __stdcall containers(void*, void* h, void* context, ContainerCallback cb) {
    const long n = list_containers(as_provider(h), nullptr, nullptr, context, cb);
    log_each("all containers listed - %ld", n);
    log_method(0x70, "list the containers");
    return n < 0 ? n : 0;
}
long __stdcall containers_by_name(void*, void* h, const char* prefix, void* context, ContainerCallback cb) {
    const long n = list_containers(as_provider(h), nullptr, prefix, context, cb);
    log_each("containers starting with '%s' listed - %ld", prefix ? prefix : "", n);
    log_method(0x78, "list the containers by name");
    return n < 0 ? n : 0;
}
long __stdcall create_container(void*, void* h, const char* name, void** out) {
    Provider* p = as_provider(h);
    if (!p || !out) {
        return kInvalidArg;
    }
    if (!name || !*name) {
        return kInvalidContainerName;
    }
    *out = new Container{kContainerMagic, p, name, container_folder(p, name)};
    log_method(0x80, "take a container to read or write (made on the drive when an update is written)");
    return 0;
}
void __stdcall close_container(void*, void* h) {
    if (Container* c = as_container(h)) {
        c->magic = 0;
        delete c;
    }
    log_method(0x88, "close a container");
}
long __stdcall blobs(void*, void* h, void* context, BlobCallback cb) {
    log_method(0x90, "list a container's pieces");
    const long n = list_blobs(as_container(h), nullptr, context, cb);
    return n < 0 ? kInvalidArg : 0;
}
long __stdcall blobs_by_name(void*, void* h, const char* prefix, void* context, BlobCallback cb) {
    log_method(0x98, "list a container's pieces by name");
    const long n = list_blobs(as_container(h), prefix, context, cb);
    return n < 0 ? kInvalidArg : 0;
}
long __stdcall read_sync(void*, void* h, const char* const* names, unsigned int* count, std::size_t size, Blob* out) {
    log_method(0xa0, "read pieces");
    if (!count) {
        return kInvalidArg;
    }
    ReadOut read;
    const long hr = read_pieces(as_container(h), names, *count, read);
    if (hr < 0) {
        return hr;
    }
    if (!out || size < read.size()) {
        return kBufferTooSmall;
    }
    *count = read.place(out);
    return 0;
}
long __stdcall read_async(void*, void* h, const char* const* names, unsigned int count, AsyncBlock* async) {
    log_method(0xa8, "read pieces, asynchronously");
    auto* job = new Job{0, 0, {}, {}, true};
    job->result = read_pieces(as_container(h), names, count, job->read);
    job->size = job->read.size();
    return begin_job(async, job, "XGameSaveReadBlobDataAsync");
}
long __stdcall read_result(void*, AsyncBlock* async, std::size_t size, Blob* out, unsigned int* count) {
    log_method(0xb0, "the pieces read - through Windows' base object");
    unsigned long long used = 0;
    const long hr = read_job(async, size, out, &used);
    if (count) {
        // The block begins with the blob array and the first name follows it directly (ReadOut::place).
        *count = hr >= 0 && out && used >= sizeof(Blob)
                     ? static_cast<unsigned int>((reinterpret_cast<const unsigned char*>(out[0].info.name) -
                                                  reinterpret_cast<const unsigned char*>(out)) / sizeof(Blob))
                     : 0;
    }
    return hr;
}
long __stdcall create_update(void*, void* h, const char* display, void** out) {
    Container* c = as_container(h);
    if (!c || !out) {
        return kInvalidArg;
    }
    *out = new Update{kUpdateMagic, c, display ? display : "", {}, {}};
    log_method(0xb8, "begin an update of a container");
    return 0;
}
void __stdcall close_update(void*, void* h) {
    if (Update* u = as_update(h)) {
        u->magic = 0;
        delete u;
    }
    log_method(0xc0, "close an update");
}
long __stdcall write_piece(void*, void* h, const char* name, const unsigned char* data, std::size_t size) {
    Update* u = as_update(h);
    if (!u || !name || (!data && size)) {
        return kInvalidArg;
    }
    u->writes.emplace_back(name, std::vector<unsigned char>(data, data + size));
    log_method(0xc8, "a piece to write in the update");
    return 0;
}
long __stdcall delete_piece(void*, void* h, const char* name) {
    Update* u = as_update(h);
    if (!u || !name) {
        return kInvalidArg;
    }
    u->deletes.emplace_back(name);
    log_method(0xd0, "a piece to delete in the update");
    return 0;
}
long __stdcall submit_sync(void*, void* h) {
    log_method(0xd8, "write the update");
    return submit(as_update(h));
}
long __stdcall submit_async(void*, void* h, AsyncBlock* async) {
    log_method(0xe0, "write the update, asynchronously");
    return begin_job(async, plain_job(submit(as_update(h)), nullptr, 0), "XGameSaveSubmitUpdateAsync");
}
long __stdcall submit_result(void*, AsyncBlock* async) {
    unsigned long long used = 0;
    log_method(0xe8, "writing the update - its result read through Windows' base object");
    return read_job(async, 0, nullptr, &used);
}

template <int Offset>
long __stdcall not_answered() {
    log_method(Offset, "not answered by the weave yet, answered 'not implemented'");
    return kNotImplemented;
}
constexpr int kMethods = 64;
template <std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = reinterpret_cast<void*>(&not_answered<static_cast<int>(I) * 8>)), ...);
}

void** table() {
    static void* t[kMethods] = {};
    static const bool made = [] {
        fill(t, std::make_index_sequence<kMethods>{});
        t[0] = reinterpret_cast<void*>(&user::query_interface);
        t[1] = reinterpret_cast<void*>(&user::add_ref);
        t[2] = reinterpret_cast<void*>(&user::release);
        const std::pair<int, void*> methods[] = {
            {0x18, reinterpret_cast<void*>(&init_provider)},   {0x20, reinterpret_cast<void*>(&init_provider_async)},
            {0x28, reinterpret_cast<void*>(&init_provider_result)}, {0x30, reinterpret_cast<void*>(&close_provider)},
            {0x38, reinterpret_cast<void*>(&quota)},           {0x40, reinterpret_cast<void*>(&quota_async)},
            {0x48, reinterpret_cast<void*>(&quota_result)},    {0x50, reinterpret_cast<void*>(&delete_sync)},
            {0x58, reinterpret_cast<void*>(&delete_async)},    {0x60, reinterpret_cast<void*>(&delete_result)},
            {0x68, reinterpret_cast<void*>(&container_info)},  {0x70, reinterpret_cast<void*>(&containers)},
            {0x78, reinterpret_cast<void*>(&containers_by_name)}, {0x80, reinterpret_cast<void*>(&create_container)},
            {0x88, reinterpret_cast<void*>(&close_container)}, {0x90, reinterpret_cast<void*>(&blobs)},
            {0x98, reinterpret_cast<void*>(&blobs_by_name)},   {0xa0, reinterpret_cast<void*>(&read_sync)},
            {0xa8, reinterpret_cast<void*>(&read_async)},      {0xb0, reinterpret_cast<void*>(&read_result)},
            {0xb8, reinterpret_cast<void*>(&create_update)},   {0xc0, reinterpret_cast<void*>(&close_update)},
            {0xc8, reinterpret_cast<void*>(&write_piece)},     {0xd0, reinterpret_cast<void*>(&delete_piece)},
            {0xd8, reinterpret_cast<void*>(&submit_sync)},     {0xe0, reinterpret_cast<void*>(&submit_async)},
            {0xe8, reinterpret_cast<void*>(&submit_result)},
        };
        for (const auto& m : methods) {
            t[m.first / 8] = m.second;
        }
        return true;
    }();
    (void)made;
    return t;
}

struct Object {
    void** table;
};
Object g_object{nullptr};

void* object() {
    static std::mutex m;
    std::lock_guard<std::mutex> lock(m);
    if (!g_object.table) {
        g_object.table = table();
    }
    return &g_object;
}

const Pair kSavePair = {"XGameSave", {0x704c3f58, 0xe629, 0x4cc2, {0xb1, 0x97, 0x30, 0x51, 0x1b, 0x99, 0x6f, 0xe2}},
                        {0x1bfff3af, 0xf14a, 0x40a3, {0x8e, 0x35, 0x9a, 0xda, 0x90, 0x65, 0x93, 0xf9}}};

} // namespace save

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

// ---- Does Windows know this process as a package? -----------------------------------------------------------
//
// Asked of Windows once (GetCurrentPackageFullName): a process Windows knows as a package is told that the room for
// its package's name is too small; a process it does not know as one gets APPMODEL_ERROR_NO_PACKAGE. When the port is
// registered with Windows as the program's package and started through it (ExCorvus, 2026-12-03: "Yes, build it"),
// the start's word "a packaged app" is true for Windows, and Windows' own runtime answers the parts that hang on a
// package itself: the package, the title's number, the permanent local storage. The weave stands in front of none of
// them then.
bool windows_knows_the_package() {
    static const bool known = [] {
        UINT32 length = 0;
        const LONG result = GetCurrentPackageFullName(&length, nullptr);
        const bool yes = result == ERROR_INSUFFICIENT_BUFFER;
        std::lock_guard<std::mutex> lock(g_log);
        std::fprintf(stderr, "[xgameruntime] Windows knows this process as a package: %s\n",
                     yes ? "yes" : "no (it is started as a program file)");
        std::fflush(stderr);
        return yes;
    }();
    return known;
}

// ---- The title's own number -----------------------------------------------------------------------------------
//
// Read in the image: fn 0x55dd264 asks the pair {973a344e-...} / {2549f142-...}, method +0x18, for one 32-bit
// number (a place for it is the one argument; an error code comes back) and lets the object go. Four functions call
// it. The image builds the name of its save configuration from that number. Measured 2026-11-29: Windows' own
// runtime, to which this pair went, takes the number from the installation's identity file (MicrosoftGame.Config)
// beside the process's program file. A process without that file beside it is told 1; started from the
// installation it is told the title's own number - and that is the case in which Windows' Xbox part sees the title
// on the account (ExCorvus, 2026-11-29: "we need to build it for my profile").
// So the weave reads the number from the installation's identity file itself and gives it; this question does not
// reach Windows' runtime. Every other method of the pair goes to Windows' object unchanged, as before. When the
// identity file cannot be read, the question goes to Windows as before, and that is written down.
namespace title {

const Pair kPair = {"the title's own interface", {0x973a344e, 0x24bf, 0x4d0f, {0x84, 0x57, 0x56, 0xc5, 0x34, 0x89, 0x2b, 0x29}},
                    {0x2549f142, 0x6419, 0x4a06, {0x97, 0xb5, 0x93, 0x1a, 0xab, 0x7c, 0x2f, 0x34}}};

std::wstring installation_folder() {
    wchar_t folder[MAX_PATH * 2] = {};
    const DWORD n = GetEnvironmentVariableW(L"WHIWHI_GAME_DIR", folder, MAX_PATH * 2);
    if (n && n < MAX_PATH * 2) {
        return folder;
    }
    if (!GetModuleFileNameW(nullptr, folder, MAX_PATH * 2)) {
        return L"";
    }
    std::wstring path = folder;
    const std::size_t cut = path.find_last_of(L"\\/");
    return cut == std::wstring::npos ? L"" : path.substr(0, cut);
}

// The number between <TitleId> and </TitleId>, written in hexadecimal. Read only, once.
bool number(unsigned* out) {
    static unsigned value = 0;
    static const bool found = [] {
        const std::wstring folder = installation_folder();
        if (folder.empty()) {
            return false;
        }
        const std::wstring file = folder + L"\\MicrosoftGame.Config";
        const HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        bool ok = false;
        if (h != INVALID_HANDLE_VALUE) {
            char text[16384] = {};
            DWORD got = 0;
            if (ReadFile(h, text, sizeof(text) - 1, &got, nullptr) && got) {
                // The file may be written with two bytes a character: keep the plain ones.
                std::string plain;
                for (DWORD i = 0; i < got; ++i) {
                    if (text[i] > 0) {
                        plain.push_back(text[i]);
                    }
                }
                const std::size_t a = plain.find("<TitleId>");
                const std::size_t b = plain.find("</TitleId>");
                if (a != std::string::npos && b != std::string::npos && b > a + 9 && b - (a + 9) <= 10) {
                    char* end = nullptr;
                    const std::string digits = plain.substr(a + 9, b - (a + 9));
                    const unsigned long parsed = std::strtoul(digits.c_str(), &end, 16);
                    if (end && *end == 0 && parsed != 0) {
                        value = static_cast<unsigned>(parsed);
                        ok = true;
                    }
                }
            }
            CloseHandle(h);
        }
        std::lock_guard<std::mutex> lock(g_log);
        if (ok) {
            std::fprintf(stderr,
                         "[xgameruntime] the title's own number: read from the installation's identity file "
                         "(MicrosoftGame.Config); the weave gives it, Windows' runtime is not asked for it\n");
        } else {
            std::fprintf(stderr,
                         "[xgameruntime] the title's own number: no identity file could be read in the installation "
                         "folder; the question goes to Windows' own runtime as before\n");
        }
        std::fflush(stderr);
        return ok;
    }();
    if (found && out) {
        *out = value;
    }
    return found;
}

struct Front {
    void** table;
    void* windows;
};

using U = unsigned long long;
constexpr int kMethods = 64;

template <int I>
U __stdcall pass_on(Front* self, U a, U b, U c, U d, U e, U f, U g) {
    using F = U(__stdcall*)(void*, U, U, U, U, U, U, U);
    return reinterpret_cast<F>((*static_cast<void***>(self->windows))[I])(self->windows, a, b, c, d, e, f, g);
}

template <std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = reinterpret_cast<void*>(&pass_on<static_cast<int>(I)>)), ...);
}

// +0x10: Windows' object is let go; when Windows says it is gone, this one goes too.
unsigned long __stdcall let_go(Front* self) {
    using F = unsigned long(__stdcall*)(void*);
    const unsigned long left = reinterpret_cast<F>((*static_cast<void***>(self->windows))[2])(self->windows);
    if (left == 0) {
        delete self;
    }
    return left;
}

// +0x18: the title's number.
long __stdcall title_number(Front* self, unsigned* out) {
    unsigned value = 0;
    if (out && number(&value)) {
        *out = value;
        static std::atomic<int> said{0};
        if (said.fetch_add(1) < 4) {
            std::lock_guard<std::mutex> lock(g_log);
            std::fprintf(stderr, "[xgameruntime] the title's own interface, method +0x18: the title's number - given by "
                                 "the weave from the installation's identity file\n");
            std::fflush(stderr);
        }
        return 0;
    }
    using F = long(__stdcall*)(void*, unsigned*);
    const long answer = reinterpret_cast<F>((*static_cast<void***>(self->windows))[3])(self->windows, out);
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[xgameruntime] the title's own interface, method +0x18: asked of Windows' own runtime, which "
                         "answered 0x%08lx\n",
                 static_cast<unsigned long>(answer));
    std::fflush(stderr);
    return answer;
}

void* front(void* windows) {
    static void* table[kMethods] = {};
    static const bool made = [] {
        fill(table, std::make_index_sequence<kMethods>{});
        table[2] = reinterpret_cast<void*>(&let_go);
        table[3] = reinterpret_cast<void*>(&title_number);
        return true;
    }();
    (void)made;
    return new Front{table, windows};
}

} // namespace title

// ---- The display: Windows answers whether HDR is on ----------------------------------------------------------
//
// The display mode interface {03f0fe74-...}/{35f07670-...} is Windows' own object; its method +0x20 is, by its shape
// and the public order, XDisplayTryEnableHdrMode(preference, information or none). The program asks it twice: fn
// 0x2481ca0 with (0, none) before it reads the mode list, and fn 0x5a38910 when it builds its own display object,
// where on the answer 1 it sets its HDR mark (4) and keeps the three numbers (FINDINGS 2026-12-01, "where the
// program's 4K comes from").
// From 2026-12-01 to 2026-12-02 the weave answered +0x20 itself, always "enabled; 0.01, 1000 and 1000 nits"
// (ExCorvus then: "the HDR is essential ... it doesn't matter if my monitor uses it"). ExCorvus, 2026-12-02: "it
// doesn't need HDR, it probably just checks if hdr is there, if not then it uses the SDR panel and if yes, it uses
// the hdr panel? it doesn't need to be a yes, it can be a correct no too". So the question goes to Windows' own
// object and its answer is the answer, for the PC's own screen: the result as it is, and the three numbers as
// Windows wrote them. The weave stands in front only to write the answer down. With HDR off for the screen that is
// "not switched on", and the program takes its plain road by itself.
namespace display {

struct HdrInformation {
    float min_tone_map_luminance;
    float max_tone_map_luminance;
    float max_full_frame_tone_map_luminance;
};

// +0x20: try to switch HDR on. Windows' own answer, passed back as it is.
std::uint32_t __stdcall try_hdr(title::Front* self, std::uint32_t preference, HdrInformation* information) {
    using F = std::uint32_t(__stdcall*)(void*, std::uint32_t, HdrInformation*);
    if (information) {
        *information = HdrInformation{};
    }
    const std::uint32_t answer =
        reinterpret_cast<F>((*static_cast<void***>(self->windows))[4])(self->windows, preference, information);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 4) {
        std::lock_guard<std::mutex> lock(g_log);
        std::fprintf(stderr,
                     "[xgameruntime] the display mode interface, method +0x20 (try to switch HDR on, preference %u, %s): "
                     "Windows' own runtime answered %u (%s) for the PC's screen",
                     preference, information ? "a place for the three numbers" : "no place for numbers", answer,
                     answer == 1 ? "HDR switched on" : answer == 0 ? "HDR not switched on" : "another answer");
        if (information) {
            std::fprintf(stderr, "; its three numbers: %g, %g and %g nits",
                         static_cast<double>(information->min_tone_map_luminance),
                         static_cast<double>(information->max_tone_map_luminance),
                         static_cast<double>(information->max_full_frame_tone_map_luminance));
        }
        std::fprintf(stderr, " - passed back as it is\n");
        std::fflush(stderr);
    }
    return answer;
}

void* front(void* windows) {
    static void* table[title::kMethods] = {};
    static const bool made = [] {
        title::fill(table, std::make_index_sequence<title::kMethods>{});
        table[2] = reinterpret_cast<void*>(&title::let_go);
        table[4] = reinterpret_cast<void*>(&try_hdr);
        return true;
    }();
    (void)made;
    return new title::Front{table, windows};
}

} // namespace display

// The program's permanent local storage (ExCorvus, 2026-11-29: "the game asks for the savefolder but it doesn't say
// where it is, because the weave is telling it where"; and: put it where Windows keeps a program's own data). The
// program asks through this pair, method +0x20 (room, a place for a text, a place for the length - the image passes
// 0x100, a buffer of its own and null: fn 0x28cb050) and builds "<answer>settings/" from the text it gets
// (fn 0x22367a0); with no answer it names a settings folder inside the installation instead. By its shape this is
// the public XPersistentLocalStorageGetPath, and Microsoft's page for it says what the answer is on each machine:
// on the console a folder at the root of a drive of its own, on a PC "a local storage folder's location on the PC".
// Windows' own runtime gives no path to a program that is not a package (woken as a packaged app it refuses the
// part with 0x8924010d, woken as an ordinary PC program with 0x80004005: both measured 2026-11-29 with a small
// test program), so the weave gives the PC's answer: a
// folder in the user's local application data, one per title, made before it is named, ending with its separator
// as the image's format needs. Stated choices: the folder's name under the local application data
// (whiwhi\permanent\<the title's number>), WHIWHI_PERMANENT_ROOT to put it elsewhere, and the failure value when
// the room is too small (Windows' 'buffer too small').
namespace permanent {

const Pair kPair = {"permanent local storage", {0xf4faf4d4, 0x2d04, 0x4fce, {0xb3, 0xe0, 0x47, 0x4a, 0x71, 0x3a, 0x3e, 0x84}},
                    {0x41a4e10c, 0x5a7e, 0x41d9, {0x8c, 0x37, 0x37, 0xbd, 0xe6, 0x2a, 0x07, 0xd6}}};

constexpr long kBufferTooSmall = static_cast<long>(0x8007007a);

void say(const char* format, ...) {
    char text[640];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[xgameruntime] permanent local storage: %s\n", text);
    std::fflush(stderr);
}

// The folder, as the text handed to the image; empty when Windows names no local application data folder.
const std::string& folder() {
    static const std::string text = [] {
        wchar_t v[MAX_PATH] = {};
        std::wstring w;
        if (GetEnvironmentVariableW(L"WHIWHI_PERMANENT_ROOT", v, MAX_PATH) && v[0]) {
            w = v;
        } else if (GetEnvironmentVariableW(L"LOCALAPPDATA", v, MAX_PATH) && v[0]) {
            unsigned number = 0;
            char name[16] = "untitled";
            if (title::number(&number)) {
                std::snprintf(name, sizeof(name), "%08x", number);
            }
            w = std::wstring(v) + L"\\whiwhi\\permanent\\" + save::widen(name);
        }
        if (w.empty()) {
            say("Windows names no local application data folder - no place to give");
            return std::string();
        }
        if (w.back() != L'\\') {
            w.push_back(L'\\');
        }
        save::make_folders(w.substr(0, w.size() - 1));
        const DWORD attributes = GetFileAttributesW(w.c_str());
        const bool there = attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
        say("the place is %s (%s)", save::narrow(w).c_str(), there ? "there" : "could NOT be made");
        return there ? save::narrow(w) : std::string();
    }();
    return text;
}

long __stdcall path(void*, std::size_t room, char* text, std::size_t* used) {
    static std::atomic<int> said{0};
    const std::string& f = folder();
    long result = 0;
    if (f.empty()) {
        result = kNotImplemented;
    } else if (!text || room < f.size() + 1) {
        result = kBufferTooSmall;
    } else {
        std::memcpy(text, f.c_str(), f.size() + 1);
    }
    if (used) {
        *used = f.empty() ? 0 : f.size() + 1;
    }
    if (said.fetch_add(1) < 4) {
        say("method +0x20: where it is (room %llu) - %s", static_cast<unsigned long long>(room),
            result == 0 ? "the place given" : result == kBufferTooSmall ? "the room is too small" : "no place");
    }
    return result;
}
long __stdcall path_size(void*, std::size_t* size) {
    static std::atomic<int> said{0};
    const std::string& f = folder();
    if (size) {
        *size = f.empty() ? 0 : f.size() + 1;
    }
    if (said.fetch_add(1) < 4) {
        say("method +0x28: how long its text is - %llu", static_cast<unsigned long long>(f.empty() ? 0 : f.size() + 1));
    }
    return f.empty() ? kNotImplemented : 0;
}

template <int Offset>
long __stdcall not_answered() {
    user::log_method("permanent local storage", Offset, "not answered by the weave yet, answered 'not implemented'");
    return kNotImplemented;
}
constexpr int kMethods = 64;
template <std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = reinterpret_cast<void*>(&not_answered<static_cast<int>(I) * 8>)), ...);
}

struct Object {
    void** table;
};

void* object() {
    static void* table[kMethods] = {};
    static Object o{nullptr};
    static const bool made = [] {
        fill(table, std::make_index_sequence<kMethods>{});
        table[0] = reinterpret_cast<void*>(&user::query_interface);
        table[1] = reinterpret_cast<void*>(&user::add_ref);
        table[2] = reinterpret_cast<void*>(&user::release);
        table[4] = reinterpret_cast<void*>(&path);
        table[5] = reinterpret_cast<void*>(&path_size);
        o.table = table;
        return true;
    }();
    (void)made;
    return &o;
}

} // namespace permanent

// The program's network part (ExCorvus, 2026-11-29: "the weave needs to answer 'yes i am logged in' at every step.
// saying it's offline is a no"; and: "it only a singular thing here ... only add some stuff to it"). Until now the
// weave answered the request for this part with "no such thing", the one "no" left on the player's strand. Windows'
// own runtime has the part (measured with a test of its own: the object is given; "what is my connection" is answered
// at once with the PC's real state, the local port likewise, and nothing was sent while it answered).
//
// So the program gets one object of the weave's at Windows' method places, with Windows' own object behind it:
//   - what the connection is (+0x78) and the notice when it changes (+0x80, +0x88): Windows, unchanged both ways;
//   - the local port (+0x18, and asked "tell me later" +0x20 with its result +0x28): Windows, unchanged;
//   - the questions about a server (+0x40, +0x48, +0x50, their wide-text forms +0x58, +0x60, +0x68, and the
//     certificate check +0x70) stay with the weave: nothing of them reaches Windows' runtime. An asked-later one is
//     begun and finished on the program's own block through Windows' base object, as a failed request arrives, with a
//     result that says the connection could not be made. That result code is the weave's own choice.
// Sending stays closed as before (the network functions the program imports are refused by the weave).
// Windows' answers are written down as they come: inside the program's process Windows has refused things a small
// test program gets, and "not ready" would make the program wait for the network before its window. That would be
// Windows' true answer and is left standing.
namespace network {

constexpr long kCannotConnect = static_cast<long>(0x80072EFDL);  // the weave's own choice for a server question

struct Front {
    void** table;
    void* windows;
};
Front g_front{nullptr, nullptr};
std::atomic<unsigned long long> g_asked{0};

void say(const char* format, ...) {
    char text[900];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[xgameruntime] the network part: %s\n", text);
    std::fflush(stderr);
}

void* windows_method(Front* self, int offset) {
    return (*static_cast<void***>(self->windows))[offset / 8];
}

// +0x18: the local port, answered at once.
long __stdcall port_now(Front* self, unsigned short* port) {
    using F = long(__stdcall*)(void*, unsigned short*);
    const long hr = reinterpret_cast<F>(windows_method(self, 0x18))(self->windows, port);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 4) {
        say("method +0x18, the local port: Windows answered 0x%08lx, port %u", static_cast<unsigned long>(hr),
            (hr >= 0 && port) ? static_cast<unsigned>(*port) : 0u);
    }
    return hr;
}
// +0x20: the local port, asked "tell me later"; +0x28: its result.
long __stdcall port_later(Front* self, void* async) {
    using F = long(__stdcall*)(void*, void*);
    const long hr = reinterpret_cast<F>(windows_method(self, 0x20))(self->windows, async);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 4) {
        say("method +0x20, the local port asked for later: Windows answered 0x%08lx", static_cast<unsigned long>(hr));
    }
    return hr;
}
long __stdcall port_result(Front* self, void* async, unsigned short* port) {
    using F = long(__stdcall*)(void*, void*, unsigned short*);
    const long hr = reinterpret_cast<F>(windows_method(self, 0x28))(self->windows, async, port);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 4) {
        say("method +0x28, the result of the local port asked for later: Windows answered 0x%08lx, port %u",
            static_cast<unsigned long>(hr), (hr >= 0 && port) ? static_cast<unsigned>(*port) : 0u);
    }
    return hr;
}

// +0x78: what the connection is. Sixteen bytes: three numbers and a byte the program reads as "ready".
long __stdcall connection(Front* self, unsigned* answer) {
    using F = long(__stdcall*)(void*, unsigned*);
    unsigned before[4] = {};
    if (answer) {
        std::memcpy(before, answer, sizeof(before));
    }
    const long hr = reinterpret_cast<F>(windows_method(self, 0x78))(self->windows, answer);
    unsigned now[4] = {};
    if (answer) {
        std::memcpy(now, answer, sizeof(now));
    }
    static std::mutex lock;
    static long last_hr = 1;
    static unsigned last[4] = {};
    static unsigned long long asks = 0;
    static int said = 0;
    std::lock_guard<std::mutex> guard(lock);
    ++asks;
    const bool changed = hr != last_hr || std::memcmp(now, last, sizeof(now)) != 0;
    if ((changed && said < 48) || (asks & (asks - 1)) == 0) {
        ++said;
        last_hr = hr;
        std::memcpy(last, now, sizeof(now));
        say("method +0x78, what the connection is (ask %llu)%s: Windows answered 0x%08lx; its numbers %u, %u, %u; the "
            "byte read as 'ready' %u (the other three bytes %u %u %u)",
            asks, changed ? ", a new answer" : "", static_cast<unsigned long>(hr), now[0], now[1], now[2], now[3] & 0xff,
            (now[3] >> 8) & 0xff, (now[3] >> 16) & 0xff, (now[3] >> 24) & 0xff);
    }
    return hr;
}
// +0x80: tell me when the connection changes; +0x88: stop telling me. Windows calls the program's own function.
long __stdcall notice_on(Front* self, void* queue, void* context, void* callback, void* token) {
    using F = long(__stdcall*)(void*, void*, void*, void*, void*);
    const long hr = reinterpret_cast<F>(windows_method(self, 0x80))(self->windows, queue, context, callback, token);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 8) {
        say("method +0x80, tell me when the connection changes: Windows answered 0x%08lx",
            static_cast<unsigned long>(hr));
    }
    return hr;
}
unsigned long long __stdcall notice_off(Front* self, unsigned long long token, unsigned long long wait) {
    using F = unsigned long long(__stdcall*)(void*, unsigned long long, unsigned long long);
    const unsigned long long answer = reinterpret_cast<F>(windows_method(self, 0x88))(self->windows, token, wait);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 8) {
        say("method +0x88, stop telling me: handed to Windows (answer 0x%llx)", answer);
    }
    return answer;
}

// The questions about a server. Nothing of them reaches Windows' runtime.
long server_later(user::AsyncBlock* async, const char* which, int offset) {
    static std::atomic<int> said{0};
    const long hr = save::begin_job(async, save::plain_job(kCannotConnect, nullptr, 0),
                                    "XNetworkingQuerySecurityInformationForUrlAsync");
    if (said.fetch_add(1) < 8) {
        say("method +0x%x, a question about a server (%s): kept by the weave - begun on the program's own block (0x%08lx) "
            "and finished as a request that could not connect (0x%08lx)",
            offset, which, static_cast<unsigned long>(hr), static_cast<unsigned long>(kCannotConnect));
    }
    return hr;
}
long __stdcall server_ask(Front*, const char*, user::AsyncBlock* async) { return server_later(async, "plain text", 0x40); }
long __stdcall server_ask_wide(Front*, const wchar_t*, user::AsyncBlock* async) {
    return server_later(async, "wide text", 0x58);
}
template <int Offset>
long __stdcall server_size(Front*, user::AsyncBlock* async, std::size_t* size) {
    const long hr = async ? save::read_job(async, 0, nullptr, nullptr) : save::kInvalidArg;
    if (size) {
        *size = 0;
    }
    user::log_method("the network part", Offset,
                     "the size of a server answer: kept by the weave, the request's own failure handed back");
    return hr >= 0 ? kCannotConnect : hr;
}
template <int Offset>
long __stdcall server_result(Front*, user::AsyncBlock* async) {
    const long hr = async ? save::read_job(async, 0, nullptr, nullptr) : save::kInvalidArg;
    user::log_method("the network part", Offset,
                     "a server answer: kept by the weave, the request's own failure handed back");
    return hr >= 0 ? kCannotConnect : hr;
}
long __stdcall certificate_check(Front*) {
    user::log_method("the network part", 0x70,
                     "a server's certificate checked: kept by the weave, answered 'could not connect'");
    return kCannotConnect;
}

template <int Offset>
long __stdcall not_answered() {
    user::log_method("the network part", Offset, "not answered by the weave yet, answered 'not implemented'");
    return kNotImplemented;
}
constexpr int kMethods = 64;
template <std::size_t... I>
void fill(void** table, std::index_sequence<I...>) {
    ((table[I] = reinterpret_cast<void*>(&not_answered<static_cast<int>(I) * 8>)), ...);
}

// One object for the whole run: the program asks for this part again for every single question, and lets go of it
// after each. Windows' own object behind it is asked for once and kept.
long object(void** out) {
    static void* table[kMethods] = {};
    static long windows_answer = kNoInterface;
    static const bool made = [] {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        void* windows = nullptr;
        windows_answer = f ? f(&kNetworkPair.provider, &kNetworkPair.iid, &windows) : kNoInterface;
        if (windows_answer < 0 || !windows) {
            if (windows_answer >= 0) {
                windows_answer = kNoInterface;
            }
            say("Windows' own runtime gave no object for it (0x%08lx); the program is told the same",
                static_cast<unsigned long>(windows_answer));
            return false;
        }
        fill(table, std::make_index_sequence<kMethods>{});
        table[0] = reinterpret_cast<void*>(&user::query_interface);
        table[1] = reinterpret_cast<void*>(&user::add_ref);
        table[2] = reinterpret_cast<void*>(&user::release);
        table[0x18 / 8] = reinterpret_cast<void*>(&port_now);
        table[0x20 / 8] = reinterpret_cast<void*>(&port_later);
        table[0x28 / 8] = reinterpret_cast<void*>(&port_result);
        table[0x40 / 8] = reinterpret_cast<void*>(&server_ask);
        table[0x48 / 8] = reinterpret_cast<void*>(&server_size<0x48>);
        table[0x50 / 8] = reinterpret_cast<void*>(&server_result<0x50>);
        table[0x58 / 8] = reinterpret_cast<void*>(&server_ask_wide);
        table[0x60 / 8] = reinterpret_cast<void*>(&server_size<0x60>);
        table[0x68 / 8] = reinterpret_cast<void*>(&server_result<0x68>);
        table[0x70 / 8] = reinterpret_cast<void*>(&certificate_check);
        table[0x78 / 8] = reinterpret_cast<void*>(&connection);
        table[0x80 / 8] = reinterpret_cast<void*>(&notice_on);
        table[0x88 / 8] = reinterpret_cast<void*>(&notice_off);
        g_front.table = table;
        g_front.windows = windows;
        say("Windows' own runtime gave its object; the weave's object stands in front of it (the connection and the "
            "local port are Windows' answers, the questions about a server stay with the weave)");
        return true;
    }();
    const unsigned long long asked = g_asked.fetch_add(1) + 1;
    if (asked >= 16 && (asked & (asked - 1)) == 0) {
        say("asked for %llu times so far (one object for all of them)", asked);
    }
    if (out) {
        *out = made ? &g_front : nullptr;
    }
    return made ? 0 : windows_answer;
}

} // namespace network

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
// The third value is a word of flags. The image sets bit 0x8 in it when its own load step decided that the process
// is a packaged app (the same decision lets it load the runtime library that stands beside it, which here is this
// one). That bit is the console's way of saying it, and Windows' runtime on the PC walls at it: woken with 0x8 it
// refuses every part that hangs on a package (package, display mode, speech, permanent storage, network: 0x8924010d
// each) - in a process Windows does not know as a package (measured 2026-11-29), and just the same in one it does
// know as the program's package, registered by Microsoft's own tool and known to Gaming Services as a game (starts of
// 2026-12-03 18:44, 18:56 and 19:08). Woken without it, it gives those parts. So the weave translates the word into
// the PC's form, every time: the bit 0x8 is taken out, the rest is handed on as given (ExCorvus, 2026-12-03: "the
// weave needs to translate this to something that the windows runtime doesn't wall with"; "Yes, build it"). On the
// PC, whether the process is a package is said by Windows itself (its registration), not by this bit; and where it
// is one, the parts that hang on a package go to Windows' runtime (windows_knows_the_package, QueryApiImpl).
long __stdcall InitializeApiImplEx2(void* a1, void* a2, void* a3, void* a4) {
    using F = long(__stdcall*)(void*, void*, void*, void*);
    const auto f = windows_function<F>("InitializeApiImplEx2");
    const std::uintptr_t given = reinterpret_cast<std::uintptr_t>(a3);
    const std::uintptr_t handed = given & ~static_cast<std::uintptr_t>(0x8);
    const bool package = windows_knows_the_package();
    {
        std::lock_guard<std::mutex> lock(g_log);
        std::fprintf(stderr,
                     "[xgameruntime] InitializeApiImplEx2: the image's flag word is 0x%llx%s; Windows' own runtime is "
                     "woken with 0x%llx%s%s\n",
                     static_cast<unsigned long long>(given), (given & 0x8) ? " (it says: a packaged app)" : "",
                     static_cast<unsigned long long>(handed),
                     handed != given ? " (the PC's form of the word: the console's packaged bit 0x8 taken out)" : "",
                     package ? "; Windows knows this process as a package" : "; Windows does not know this process as a package");
        std::fflush(stderr);
    }
    const long result = f ? f(a1, a2, reinterpret_cast<void*>(handed), a4) : kNotImplemented;
    log_windows_answer("InitializeApiImplEx2", result);
    return result;
}
// The image passes two identifiers and the output slot (measured at its 161 call sites: rcx and rdx point at
// identifiers in its read-only data, r8 at the caller's output variable). The pairs measured with Windows' runtime
// go to it; the pairs the weave answers itself get its own objects; every other pair is asked of Windows' runtime and
// logged once, and where Windows gives no object (and for the store) the answer is "not yet" (see the end).
long __stdcall QueryApiImpl(const GUID* provider, const GUID* iid, void** out) {
    // The parts that hang on a package: when Windows knows the process as one, Windows' own runtime answers them.
    const Pair packaged[] = {title::kPair, permanent::kPair};
    if (find_pair(packaged, provider, iid) && windows_knows_the_package()) {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        if (!f && out) {
            *out = nullptr;
        }
        const long result = f ? f(provider, iid, out) : kNoInterface;
        char text[200];
        std::snprintf(text, sizeof(text), "%s: Windows knows the package; Windows' own runtime answered 0x%08lx%s",
                      IsEqualGUID(*provider, title::kPair.provider) ? title::kPair.name : permanent::kPair.name,
                      static_cast<unsigned long>(result), result >= 0 && out && *out ? " with its object" : "");
        log_once_per_pair(provider, iid, text);
        return result;
    }
    const Pair titles[] = {title::kPair};
    if (find_pair(titles, provider, iid)) {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        void* windows = nullptr;
        const long result = f ? f(provider, iid, &windows) : kNoInterface;
        if (out) {
            *out = (result >= 0 && windows) ? title::front(windows) : nullptr;
        }
        log_once_per_pair(provider, iid,
                          result >= 0 ? "the title's own interface: Windows' own object, with the weave in front of it "
                                        "for the title's number"
                                      : "the title's own interface: Windows' own runtime gave no object");
        return result;
    }
    if (const Pair* p = find_pair(kWindowsAnswers, provider, iid)) {
        using F = long(__stdcall*)(const GUID*, const GUID*, void**);
        const auto f = windows_function<F>("QueryApiImpl");
        if (!f && out) {
            *out = nullptr;
        }
        const long result = f ? f(provider, iid, out) : kNoInterface;
        if (p == &kWindowsAnswers[3] && result >= 0 && out && *out) {
            *out = display::front(*out);  // Windows' own answer to the HDR question, written down (namespace display)
        }
        // Each part has its own count (one shared count let the base object, asked for most, crowd the others out
        // of the log): its first eight answers, then every time the answer is a new one, then at powers of two.
        static std::atomic<unsigned long long> asked[sizeof(kWindowsAnswers) / sizeof(kWindowsAnswers[0])];
        static std::atomic<long> last[sizeof(kWindowsAnswers) / sizeof(kWindowsAnswers[0])];
        const std::size_t at = static_cast<std::size_t>(p - kWindowsAnswers);
        const unsigned long long n = asked[at].fetch_add(1) + 1;
        const long before = last[at].exchange(result);
        if (n <= 8 || before != result || (n & (n - 1)) == 0) {
            std::string what = std::string("QueryApiImpl, ") + p->name + " (" + std::to_string(n) + ". time)";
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
    const Pair permanents[] = {permanent::kPair};
    if (find_pair(permanents, provider, iid)) {
        if (!out) {
            return kNoInterface;
        }
        *out = permanent::object();
        log_once_per_pair(provider, iid,
                          "permanent local storage: the weave's own object, the PC's answer (a folder in the user's "
                          "local application data)");
        return 0;
    }
    const Pair saves[] = {save::kSavePair};
    if (find_pair(saves, provider, iid)) {
        if (!out) {
            return kNoInterface;
        }
        *out = save::object();
        log_once_per_pair(provider, iid,
                          (std::string("XGameSave: the weave's own object, the saves kept on ") +
                           save::narrow(save::root()))
                              .c_str());
        return 0;
    }
    const Pair networks[] = {kNetworkPair};
    if (find_pair(networks, provider, iid)) {
        const long result = network::object(out);
        log_once_per_pair(provider, iid,
                          result >= 0 ? "XNetworking: the weave's own object in front of Windows' own (the connection "
                                        "and the local port from Windows; questions about a server kept by the weave)"
                                      : "XNetworking: Windows' own runtime gave no object");
        return result;
    }
    // Every other pair (ExCorvus, 2026-12-01: "the weave is never supposed to give a clear no as a correct answer, it
    // is supposed to say 'not yet'"): what Windows' own runtime has, Windows answers; where it gives no object, and for
    // the store (which would reach out to Microsoft's store), the answer is "not yet" (E_PENDING: the data needed is
    // not yet there), never "no such interface". Until 2026-12-01 every such pair was answered E_NOINTERFACE.
    static const GUID store = {0x0dd112ac, 0x7c24, 0x448c, {0xb9, 0x2b, 0x39, 0x60, 0xfb, 0x5b, 0xd3, 0x0c}};
    if (!out) {
        return kNotYet;
    }
    if (provider && IsEqualGUID(*provider, store)) {
        log_once_per_pair(provider, iid, "the store: answered \"not yet\" (E_PENDING); Windows' store is not asked");
        return kNotYet;
    }
    using F = long(__stdcall*)(const GUID*, const GUID*, void**);
    const auto f = windows_function<F>("QueryApiImpl");
    void* windows = nullptr;
    const long result = f ? f(provider, iid, &windows) : kNotYet;
    if (result >= 0 && windows) {
        *out = windows;
        log_once_per_pair(provider, iid, "Windows' own runtime answered with its object");
        return result;
    }
    char text[160];
    std::snprintf(text, sizeof(text),
                  "Windows' own runtime gave no object (0x%08lx) - answered \"not yet\" (E_PENDING)",
                  static_cast<unsigned long>(result));
    log_once_per_pair(provider, iid, text);
    return kNotYet;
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
