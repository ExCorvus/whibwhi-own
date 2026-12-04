// The ray-tracing builder's own DXIL through Microsoft's tools and llvm.copysign.fxd, read in memory (ExCorvus,
// 2026-12-04: "Yes, do that"). Built by door\build.cmd, run with "door\build.cmd builder".
//
// The library is read, read-only, into memory: the port's XboxBvhBuilder.dll, or the one named as the argument. For
// every shader container in it ("DXBC" with a size and a table of parts that hold together):
// 1. Microsoft's validator (dxil.dll of the Windows SDK) on the container as the installation has it;
// 2. Microsoft's disassembler (dxcompiler.dll) gives the module as text, kept in memory only;
// 3. llvm.copysign.fxd writes its copysigns with DXIL's own operations;
// 4. Microsoft's assembler makes a container of the written text, and Microsoft's validator answers it.
//
// Nothing of the program is written to disk or printed: of Microsoft's messages only their kinds (the words after
// "error:" or "warning:", up to any "note:"; quoted words kept only when they name a function, a note or a target
// of a module, numbers as #), with counts; the lines llvm.copysign.fxd leaves as they are are counted, not shown.

#include "llvm_copysign_fxd.hpp"
#include "microsoft_tools.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
using door_check::assemble;
using door_check::blob_of;
using door_check::disassemble;
using door_check::load_microsoft;
using door_check::Microsoft;
using door_check::release;
using door_check::validate;

struct Container
{
    size_t offset;
    uint32_t size;
};

uint32_t u32(const std::vector<uint8_t> &bytes, size_t at)
{
    uint32_t value;
    std::memcpy(&value, bytes.data() + at, 4);
    return value;
}

std::vector<Container> find_containers(const std::vector<uint8_t> &bytes)
{
    std::vector<Container> found;
    for (size_t i = 0; i + 32 <= bytes.size(); ++i)
    {
        if (std::memcmp(bytes.data() + i, "DXBC", 4) != 0)
            continue;
        const uint32_t size = u32(bytes, i + 24);
        const uint32_t parts = u32(bytes, i + 28);
        if (size < 32 || i + size > bytes.size() || parts == 0 || parts > 64 || 32 + 4ull * parts > size)
            continue;
        bool holds = true;
        for (uint32_t p = 0; p < parts && holds; ++p)
            holds = u32(bytes, i + 32 + 4 * p) + 8ull <= size;
        if (!holds)
            continue;
        found.push_back({i, size});
        i += size - 1;
    }
    return found;
}

bool named(const std::string &quoted)
{
    return quoted.rfind("xbox.", 0) == 0 || quoted.rfind("llvm.", 0) == 0 || quoted.rfind("dx.", 0) == 0 ||
           quoted.rfind("dxil-", 0) == 0;
}

// The kind of one line of Microsoft's messages, or nothing for a line that is not one.
std::string kind_of(const std::string &line)
{
    std::string level = "error: ";
    size_t at = line.find(level);
    if (at == std::string::npos)
    {
        level = "warning: ";
        at = line.find(level);
        if (at == std::string::npos)
            return std::string();
    }
    std::string words = line.substr(at + level.size());
    const size_t note = words.find("note:");
    if (note != std::string::npos)
        words.resize(note);
    std::string kind = level;
    bool in_quote = false;
    std::string quoted;
    for (const char c : words)
    {
        if (c == '\'')
        {
            if (in_quote)
                kind += named(quoted) ? "'" + quoted + "'" : "'...'";
            else
                quoted.clear();
            in_quote = !in_quote;
            continue;
        }
        if (in_quote)
        {
            quoted += c;
            continue;
        }
        if (c >= '0' && c <= '9')
        {
            if (kind.back() != '#')
                kind += '#';
            continue;
        }
        if (c == '\r' || c == '\n')
            continue;
        kind += c;
    }
    if (in_quote)
        kind += "'...'";
    while (!kind.empty() && kind.back() == ' ')
        kind.pop_back();
    return kind;
}

struct Tally
{
    unsigned shaders = 0;
    unsigned times = 0;
};

// Adds the kinds of one shader's messages: each kind once to its count of shaders, every line to its count of times.
void add_kinds(std::map<std::string, Tally> &tally, const std::string &words)
{
    std::set<std::string> seen;
    size_t start = 0;
    while (start <= words.size())
    {
        size_t end = words.find('\n', start);
        if (end == std::string::npos)
            end = words.size();
        const std::string kind = kind_of(words.substr(start, end - start));
        if (!kind.empty())
        {
            tally[kind].times++;
            if (seen.insert(kind).second)
                tally[kind].shaders++;
        }
        start = end + 1;
    }
}

void print_tally(const char *title, const std::map<std::string, Tally> &tally)
{
    std::printf("%s\n", title);
    if (tally.empty())
    {
        std::printf("   (none)\n");
        return;
    }
    std::vector<std::pair<std::string, Tally>> rows(tally.begin(), tally.end());
    std::stable_sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) {
        return a.second.shaders != b.second.shaders ? a.second.shaders > b.second.shaders : a.first < b.first;
    });
    for (const auto &row : rows)
        std::printf("   %3u shader(s), %4u time(s): %s\n", row.second.shaders, row.second.times, row.first.c_str());
}
} // namespace

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string library = argc > 1 ? argv[1] : "C:\\whiwhi-alpha\\game\\XboxBvhBuilder.dll";
    std::vector<uint8_t> bytes;
    {
        FILE *file = nullptr;
        if (fopen_s(&file, library.c_str(), "rb") != 0 || !file)
        {
            std::printf("the library %s cannot be read\n", library.c_str());
            return 2;
        }
        uint8_t chunk[65536];
        size_t n = 0;
        while ((n = std::fread(chunk, 1, sizeof(chunk), file)) > 0)
            bytes.insert(bytes.end(), chunk, chunk + n);
        std::fclose(file);
    }
    const std::vector<Container> containers = find_containers(bytes);
    std::printf("[door] the ray-tracing builder's own DXIL through Microsoft's tools and llvm.copysign.fxd, in memory\n");
    std::printf("   %zu shader container(s) in %s (%zu bytes, read only)\n", containers.size(), library.c_str(),
                bytes.size());

    Microsoft tools;
    if (!load_microsoft(tools))
        return 3;

    std::map<std::string, Tally> before, not_assembled, after;
    unsigned valid_before = 0, disassembled = 0, assembled = 0, valid_after = 0;
    unsigned with_copysign = 0, written = 0, not_yet = 0, declarations_removed = 0;
    std::map<std::string, unsigned> not_disassembled;

    for (const Container &container : containers)
    {
        IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
        std::string words;
        if (validate(tools, original, words, false))
            valid_before++;
        else
            add_kinds(before, words);

        HRESULT hr = S_OK;
        std::string text = disassemble(tools, original, &hr);
        release(original);
        if (text.empty())
        {
            char code[16];
            std::snprintf(code, sizeof(code), "0x%08lx", static_cast<unsigned long>(hr));
            not_disassembled[code]++;
            continue;
        }
        disassembled++;

        const door::CopysignFxd fxd = door::llvm_copysign_fxd(text);
        if (fxd.written || fxd.not_yet)
            with_copysign++;
        written += fxd.written;
        not_yet += fxd.not_yet;
        declarations_removed += fxd.declaration_removed ? 1 : 0;

        IDxcBlob *container_written = assemble(tools, text, words);
        std::fill(text.begin(), text.end(), '\0');
        text.clear();
        if (!container_written)
        {
            add_kinds(not_assembled, words);
            continue;
        }
        assembled++;
        if (validate(tools, container_written, words, false))
            valid_after++;
        else
            add_kinds(after, words);
        release(container_written);
    }

    std::printf("1. Microsoft's validator on the containers as the installation has them: %u valid of %zu\n",
                valid_before, containers.size());
    print_tally("   its messages, by kind:", before);
    std::printf("2. Microsoft's disassembler gave the text of %u of %zu\n", disassembled, containers.size());
    for (const auto &failure : not_disassembled)
        std::printf("   no text: %u time(s) %s\n", failure.second, failure.first.c_str());
    std::printf("3. llvm.copysign.fxd: copysign in %u shader(s); %u call(s) written with DXIL's own operations, %u not "
                "yet; the declaration taken out in %u\n",
                with_copysign, written, not_yet, declarations_removed);
    std::printf("4. Microsoft's assembler made a container of %u of %u texts\n", assembled, disassembled);
    print_tally("   its messages where it made none, by kind:", not_assembled);
    std::printf("   Microsoft's validator on the written containers: %u valid of %u\n", valid_after, assembled);
    print_tally("   its messages, by kind:", after);
    return 0;
}
