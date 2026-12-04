// The ray-tracing builder's own DXIL through Microsoft's tools and llvm.copysign.fxd, read in memory (ExCorvus,
// 2026-12-04: "Yes, do that"). Built by door\build.cmd, run with "door\build.cmd builder".
//
// The library is read, read-only, into memory: the port's XboxBvhBuilder.dll, or the one named as the argument. For
// every shader container in it ("DXBC" with a size and a table of parts that hold together):
// 1. Microsoft's validator (dxil.dll of the Windows SDK) on the container as the installation has it;
// 2. Microsoft's disassembler (dxcompiler.dll) gives the module as text, kept in memory only;
// 3. llvm.copysign.fxd writes its copysigns with DXIL's own operations, and module_head_fxd the module's head in
//    Windows' form (the target name, the note's options, and with the lane count shader model 6.6 and its handles);
// 4. Microsoft's assembler makes a container of the written text, and Microsoft's validator answers it.
//
// Nothing of the program is written to disk or printed: of Microsoft's messages only their kinds (the words after
// "error:" or "warning:", up to any "note:"; quoted words kept only when they name a function, a note or a target
// of a module, numbers as #), with counts; the lines llvm.copysign.fxd leaves as they are are counted, not shown.

#include "llvm_copysign_fxd.hpp"
#include "microsoft_tools.hpp"
#include "module_head_fxd.hpp"
#include "xbox_arithmetic_fxd.hpp"
#include "xbox_lane_fxd.hpp"
#include "xbox_memory_fxd.hpp"
#include "xbox_typed_fxd.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <regex>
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

// The note 'xbox.compiler.options', read from Microsoft's disassembly in memory (ExCorvus, 2026-12-04: "Yes, read
// it"): its shape, and of its strings only what is plainly a name. An option written with a value ("-X value",
// "-X=value") gives its name only; any other string is shown as its length.
struct Metadata
{
    std::map<std::string, std::vector<std::string>> nodes; // "!12" -> its operands
    std::map<std::string, std::vector<std::string>> named; // "xbox.compiler.options" -> its operands
};

// The operands inside "!{" ... "}" at `open`, split at the commas of this level; strings (!"...") and nested lists
// are kept whole. `close` gets the place of the closing brace.
std::vector<std::string> operands_at(const std::string &line, size_t open, size_t &close)
{
    std::vector<std::string> operands;
    std::string current;
    int depth = 0;
    bool in_string = false;
    close = std::string::npos;
    for (size_t i = open + 2; i < line.size(); ++i)
    {
        const char c = line[i];
        if (in_string)
        {
            current += c;
            if (c == '"')
                in_string = false;
            continue;
        }
        if (c == '"')
        {
            in_string = true;
            current += c;
            continue;
        }
        if (c == '{' || c == '(' || c == '<' || c == '[')
            depth++;
        if (c == '}' && depth == 0)
        {
            close = i;
            break;
        }
        if (c == '}' || c == ')' || c == '>' || c == ']')
            depth--;
        if (c == ',' && depth == 0)
        {
            operands.push_back(current);
            current.clear();
            continue;
        }
        current += c;
    }
    if (!current.empty())
        operands.push_back(current);
    for (std::string &operand : operands)
    {
        const size_t first = operand.find_first_not_of(' ');
        const size_t last = operand.find_last_not_of(' ');
        operand = first == std::string::npos ? std::string() : operand.substr(first, last - first + 1);
    }
    return operands;
}

Metadata read_metadata(const std::string &text)
{
    Metadata metadata;
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(start, end - start);
        start = end + 1;
        if (line.size() < 4 || line[0] != '!')
            continue;
        const size_t equals = line.find(" = ");
        const size_t open = line.find("!{", equals == std::string::npos ? 0 : equals);
        if (equals == std::string::npos || open == std::string::npos)
            continue;
        size_t close = 0;
        std::vector<std::string> operands = operands_at(line, open, close);
        const std::string name = line.substr(0, equals);
        if (name.size() > 1 && name[1] >= '0' && name[1] <= '9')
            metadata.nodes[name] = std::move(operands);
        else
            metadata.named[name.substr(1)] = std::move(operands);
    }
    return metadata;
}

std::string operand_kind(const std::string &operand)
{
    if (operand.rfind("!\"", 0) == 0)
        return "string";
    if (operand == "null")
        return "null";
    if (operand.size() > 1 && operand[0] == '!' && operand[1] >= '0' && operand[1] <= '9')
        return "node";
    const size_t space = operand.find(' ');
    return space == std::string::npos ? "other" : operand.substr(0, space);
}

std::string string_of(const std::string &operand)
{
    std::string out;
    for (size_t i = 2; i + 1 < operand.size(); ++i)
    {
        if (operand[i] == '\\' && i + 2 < operand.size() - 1)
        {
            out += static_cast<char>(std::stoi(operand.substr(i + 1, 2), nullptr, 16));
            i += 2;
        }
        else
        {
            out += operand[i];
        }
    }
    return out;
}

bool plainly_a_name(const std::string &s)
{
    if (s.empty() || s.size() > 48)
        return false;
    for (const char c : s)
    {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' ||
              c == '-'))
            return false;
    }
    return true;
}

// The names in one string of the note.
std::vector<std::string> names_in(const std::string &s)
{
    std::vector<std::string> names;
    if (!s.empty() && (s[0] == '-' || s[0] == '/'))
    {
        size_t at = 0;
        while (at < s.size())
        {
            const size_t next = s.find(' ', at);
            const std::string token = s.substr(at, next == std::string::npos ? std::string::npos : next - at);
            if (!token.empty() && (token[0] == '-' || token[0] == '/'))
                names.push_back(token.substr(0, token.find_first_of("=:")));
            if (next == std::string::npos)
                break;
            at = next + 1;
        }
        return names;
    }
    names.push_back(plainly_a_name(s) ? s : "(a string of " + std::to_string(s.size()) + " characters)");
    return names;
}

struct NoteTally
{
    unsigned with_note = 0;
    std::map<std::string, unsigned> shapes;
    std::map<std::string, unsigned> names;
    std::map<std::string, std::set<std::string>> numbers; // name -> the numbers written right after it
    std::map<std::string, unsigned> shader_models;         // "cs 6.5" -> shaders
    std::map<std::string, unsigned> versions;              // "dx.valver 1.5" -> shaders
    std::map<std::string, unsigned> entry_tags;            // the entry's property tags, as numbers -> shaders
    std::map<std::string, unsigned> resources;             // "UAV kind 11, extra tags 1" -> resources
    std::map<std::string, unsigned> handle_calls;          // "createHandle: index constant" -> calls
    std::map<std::string, unsigned> named;                 // names of the module's named notes -> shaders
};

std::string number_of(const std::string &operand);

// The resources the module declares (DXIL's dx.resources: lists of SRVs, UAVs, CBVs and samplers), by class, kind
// and the tags of their extra properties; and how its handles are made. Only numbers and DXIL's own names.
void read_resources(const Metadata &metadata, const std::string &text, NoteTally &tally)
{
    for (const auto &named : metadata.named)
        tally.named[named.first]++;
    const auto lists = metadata.named.find("dx.resources");
    if (lists != metadata.named.end() && !lists->second.empty())
    {
        const auto top = metadata.nodes.find(lists->second[0]);
        static const char *const kClasses[4] = {"SRV", "UAV", "CBV", "sampler"};
        for (size_t c = 0; top != metadata.nodes.end() && c < top->second.size() && c < 4; ++c)
        {
            const auto list = metadata.nodes.find(top->second[c]);
            if (list == metadata.nodes.end())
                continue;
            for (const std::string &entry_id : list->second)
            {
                const auto entry = metadata.nodes.find(entry_id);
                if (entry == metadata.nodes.end())
                    continue;
                const std::vector<std::string> &e = entry->second;
                std::string what = kClasses[c];
                if ((c == 0 || c == 1) && e.size() > 6)
                    what += " kind " + number_of(e[6]);
                if (c == 3 && e.size() > 6)
                    what += " sampler kind " + number_of(e[6]);
                if (e.size() > 5)
                    what += number_of(e[5]) == "-1" ? ", unbounded" : (number_of(e[5]) == "1" ? "" : ", a range");
                if (c == 1 && e.size() > 9)
                {
                    // A UAV's flags: globally coherent, with a counter, rasterizer ordered.
                    what += number_of(e[7]) == "true" ? ", globally coherent" : "";
                    what += number_of(e[8]) == "true" ? ", with a counter" : "";
                    what += number_of(e[9]) == "true" ? ", rasterizer ordered" : "";
                }
                const size_t extra_at = c == 0 ? 8 : c == 1 ? 10 : c == 2 ? 7 : 7;
                if (e.size() > extra_at && e[extra_at] != "null")
                {
                    const auto extra = metadata.nodes.find(e[extra_at]);
                    std::string tags;
                    for (size_t i = 0; extra != metadata.nodes.end() && i + 1 < extra->second.size(); i += 2)
                        tags += (tags.empty() ? "" : " ") + number_of(extra->second[i]);
                    what += ", extra tags " + tags;
                }
                tally.resources[what]++;
            }
        }
    }
    static const char *const kOps[] = {"@dx.op.createHandle(", "@dx.op.createHandleFromBinding(",
                                       "@dx.op.createHandleFromHeap(", "@dx.op.annotateHandle(",
                                       "@dx.op.createHandleForLib("};
    for (const char *op : kOps)
    {
        size_t at = 0;
        while ((at = text.find(op, at)) != std::string::npos)
        {
            const size_t line_start = text.rfind('\n', at) + 1;
            if (text.compare(line_start, 8, "declare ") != 0)
            {
                std::string kind = std::string(op + 1, std::strlen(op) - 2);
                if (std::strcmp(op, "@dx.op.createHandle(") == 0)
                {
                    // createHandle(i32 57, i8 class, i32 range, i32 index, i1 non-uniform): is the index a constant?
                    const size_t close = text.find(')', at);
                    const std::string args = text.substr(at, close - at);
                    size_t comma = 0;
                    for (int n = 0; n < 3 && comma != std::string::npos; ++n)
                        comma = args.find(',', comma + 1);
                    const bool constant = comma != std::string::npos && args.find('%', comma) > args.find(',', comma + 1);
                    kind += constant ? ": the index a constant" : ": the index a value";
                }
                tally.handle_calls[kind]++;
            }
            at += std::strlen(op);
        }
    }
}

// The number in a typed constant ("i32 5" -> "5").
std::string number_of(const std::string &operand)
{
    const size_t space = operand.find(' ');
    return space == std::string::npos ? operand : operand.substr(space + 1);
}

// The shader model the module says, and the tags of its entry's properties (DXIL's dx.entryPoints: the entry, its
// name, its signatures, its resources, then its properties as pairs of a tag and a value).
void read_model_and_entry(const Metadata &metadata, NoteTally &tally)
{
    const auto model = metadata.named.find("dx.shaderModel");
    if (model != metadata.named.end() && !model->second.empty())
    {
        const auto node = metadata.nodes.find(model->second[0]);
        if (node != metadata.nodes.end() && node->second.size() == 3)
            tally.shader_models[string_of(node->second[0]) + " " + number_of(node->second[1]) + "." +
                                number_of(node->second[2])]++;
    }
    // The DXIL version the module says, and the validator version it is made for.
    for (const char *name : {"dx.version", "dx.valver"})
    {
        std::string said = "(none)";
        const auto named = metadata.named.find(name);
        if (named != metadata.named.end() && !named->second.empty())
        {
            const auto node = metadata.nodes.find(named->second[0]);
            if (node != metadata.nodes.end() && node->second.size() == 2)
                said = number_of(node->second[0]) + "." + number_of(node->second[1]);
        }
        tally.versions[std::string(name) + " " + said]++;
    }
    const auto entries = metadata.named.find("dx.entryPoints");
    if (entries == metadata.named.end() || entries->second.empty())
        return;
    const auto entry = metadata.nodes.find(entries->second[0]);
    if (entry == metadata.nodes.end() || entry->second.size() < 5)
        return;
    const auto properties = metadata.nodes.find(entry->second[4]);
    if (properties == metadata.nodes.end())
    {
        tally.entry_tags["(none)"]++;
        return;
    }
    std::string tags;
    for (size_t i = 0; i + 1 < properties->second.size(); i += 2)
        tags += (tags.empty() ? "" : ", ") + number_of(properties->second[i]);
    tally.entry_tags[tags]++;
}

void describe_node(const Metadata &metadata, const std::string &id, int depth, std::string &shape,
                   std::set<std::string> &names, std::map<std::string, std::set<std::string>> &numbers)
{
    const auto node = metadata.nodes.find(id);
    if (node == metadata.nodes.end() || depth > 4)
    {
        shape += "?";
        return;
    }
    shape += "{";
    std::string last_name;
    for (size_t i = 0; i < node->second.size(); ++i)
    {
        const std::string &operand = node->second[i];
        const std::string kind = operand_kind(operand);
        if (i)
            shape += ", ";
        if (kind == "node")
        {
            describe_node(metadata, operand, depth + 1, shape, names, numbers);
            last_name.clear();
            continue;
        }
        shape += kind;
        if (kind == "string")
        {
            const std::vector<std::string> found = names_in(string_of(operand));
            for (const std::string &name : found)
                names.insert(name);
            last_name = found.size() == 1 ? found[0] : std::string();
        }
        else if ((kind == "i1" || kind == "i8" || kind == "i16" || kind == "i32" || kind == "i64") && !last_name.empty())
        {
            numbers[last_name].insert(operand.substr(operand.find(' ') + 1));
        }
    }
    shape += "}";
}

void read_the_note(const std::string &text, NoteTally &tally)
{
    const Metadata metadata = read_metadata(text);
    read_model_and_entry(metadata, tally);
    read_resources(metadata, text, tally);
    const auto note = metadata.named.find("xbox.compiler.options");
    if (note == metadata.named.end())
        return;
    tally.with_note++;
    std::string shape;
    std::set<std::string> names;
    for (size_t i = 0; i < note->second.size(); ++i)
    {
        if (i)
            shape += ", ";
        describe_node(metadata, note->second[i], 0, shape, names, tally.numbers);
    }
    tally.shapes[shape]++;
    for (const std::string &name : names)
        tally.names[name]++;
}

// The forms of the program's own "xbox." functions, read from Microsoft's disassembly in memory (ExCorvus,
// 2026-12-04: "Yes, write them"): each declaration's types and attributes, and for the eleven arithmetic forms how
// their calls are made: which operands are constants (of the first, DXIL's place for the number of the operation, its
// values), what makes their operands of pair types, and what takes their results. Only types, numbers and the names
// of operations; none of the program's own text.
const char *const kArithmetic[] = {"xbox.V_CNDMASK_B32", "xbox.BFI",          "xbox.Min3_F32",       "xbox.Max3_F32",
                                   "xbox.Med3_F32",      "xbox.Min3_U32",     "xbox.Max3_U32",       "xbox.Med3_U32",
                                   "xbox.V_ALIGNBYTE_B32", "xbox.V_PK_MIN_F16", "xbox.V_PK_MAX_F16"};

// The nine lane functions ("build.cmd lanes").
const char *const kLanes[] = {"xbox.LaneSwizzle.i32", "xbox.ReadLane.i32",    "xbox.GetLaneID",
                              "xbox.MakeUniform.i32", "xbox.MakeUniform.i64", "xbox.Ballot64",
                              "xbox.MBCNT64",         "xbox.S_BCNT1_U64",     "xbox.WaveMin_U32"};

struct XboxTally
{
    std::map<std::string, unsigned> constants;           // "xbox.LaneSwizzle.i32 operand 2: 1055 (and ...)" -> calls
    std::map<std::string, unsigned> shader_facts;        // the lane functions' shaders: lane count asked, flags
    std::map<std::string, unsigned> value_made_by;       // "xbox.ReadLane.i32 operand 2: call @..." -> times
    std::map<std::string, unsigned> declarations;        // "xbox.BFI: i32 (i32, i32, i32, i32) nounwind" -> shaders
    std::map<std::string, unsigned> calls;               // name -> calls
    std::map<std::string, std::set<std::string>> ops;    // name -> the values of its first operand
    std::map<std::string, unsigned> operands;            // "xbox.BFI operand 1 (i32): a constant" -> calls
    std::map<std::string, unsigned> made_by;             // "... operand 2 ({ i32, i32 }): insertvalue" -> times
    std::map<std::string, unsigned> taken_by;            // "xbox.V_PK_MIN_F16's result: extractvalue" -> times
    std::map<std::string, unsigned> with_halves;         // the shader flags of the shaders with V_PK_* -> shaders
    std::map<std::string, unsigned> shapes;              // a call's shape (names %v, numbers K) -> calls
};

// The arguments inside the parentheses that open at `open`, split at the commas of their own level.
std::vector<std::string> arguments_at(const std::string &line, size_t open)
{
    std::vector<std::string> arguments;
    std::string current;
    int depth = 0;
    bool in_string = false;
    for (size_t i = open + 1; i < line.size(); ++i)
    {
        const char c = line[i];
        if (in_string)
        {
            current += c;
            in_string = c != '"';
            continue;
        }
        if (c == '"')
        {
            in_string = true;
            current += c;
            continue;
        }
        if (c == ')' && depth == 0)
            break;
        if (c == '{' || c == '(' || c == '<' || c == '[')
            depth++;
        if (c == '}' || c == ')' || c == '>' || c == ']')
            depth--;
        if (c == ',' && depth == 0)
        {
            arguments.push_back(current);
            current.clear();
            continue;
        }
        current += c;
    }
    if (!current.empty())
        arguments.push_back(current);
    for (std::string &argument : arguments)
    {
        const size_t first = argument.find_first_not_of(' ');
        const size_t last = argument.find_last_not_of(' ');
        argument = first == std::string::npos ? std::string() : argument.substr(first, last - first + 1);
    }
    return arguments;
}

// An argument's type and value ("{ i32, i32 } %12" -> "{ i32, i32 }", "%12").
void type_and_value(const std::string &argument, std::string &type, std::string &value)
{
    size_t end = 0;
    if (!argument.empty() && (argument[0] == '{' || argument[0] == '<'))
    {
        int depth = 0;
        for (; end < argument.size(); ++end)
        {
            if (argument[end] == '{' || argument[end] == '<')
                depth++;
            if ((argument[end] == '}' || argument[end] == '>') && --depth == 0)
            {
                ++end;
                break;
            }
        }
    }
    else
    {
        end = argument.find(' ');
        if (end == std::string::npos)
            end = argument.size();
    }
    type = argument.substr(0, end);
    value = end < argument.size() ? argument.substr(end + 1) : std::string();
}

// The name of the operation of an instruction line ("%3 = insertvalue ..." -> "insertvalue"; a call -> "call @name").
std::string operation_of(const std::string &line)
{
    const size_t equals = line.find(" = ");
    size_t at = line.find_first_not_of(' ', equals == std::string::npos ? 0 : equals + 3);
    if (at == std::string::npos)
        return "?";
    if (line.compare(at, 5, "tail ") == 0)
        at += 5;
    const size_t end = line.find(' ', at);
    const std::string word = line.substr(at, end == std::string::npos ? std::string::npos : end - at);
    if (word != "call")
        return word;
    const size_t callee = line.find('@', at);
    const size_t open = callee == std::string::npos ? std::string::npos : line.find('(', callee);
    return callee == std::string::npos ? "call (indirect)" : "call @" + line.substr(callee + 1, open - callee - 1);
}

bool names_value(const std::string &line, const std::string &name)
{
    size_t at = 0;
    while ((at = line.find(name, at)) != std::string::npos)
    {
        const size_t after = at + name.size();
        const char c = after < line.size() ? line[after] : ' ';
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '$' || c == '-'))
            return true;
        at = after;
    }
    return false;
}

// The twelve functions for memory by GPU address ("build.cmd memory").
const char *const kMemory[] = {"xbox.global_load_dword_with_cache",   "xbox.global_load_dwordx2_with_cache",
                               "xbox.global_load_dwordx3_with_cache", "xbox.global_load_dwordx4_with_cache",
                               "xbox.s_load_dword_with_cache",        "xbox.global_store_dword_with_cache",
                               "xbox.global_store_dwordx3_with_cache", "xbox.global_store_dwordx4_with_cache",
                               "xbox.global_atomic_add",              "xbox.global_atomic_sub",
                               "xbox.global_atomic_fmin",             "xbox.global_atomic_fmax"};

// The parts of an instruction's operand list split at the commas of its own level.
std::vector<std::string> pieces_of(const std::string &text)
{
    std::vector<std::string> pieces;
    std::string current;
    int depth = 0;
    for (const char c : text)
    {
        if (c == '(' || c == '{' || c == '[' || c == '<')
            depth++;
        if (c == ')' || c == '}' || c == ']' || c == '>')
            depth--;
        if (c == ',' && depth == 0)
        {
            pieces.push_back(current);
            current.clear();
            continue;
        }
        current += c;
    }
    pieces.push_back(current);
    for (std::string &piece : pieces)
    {
        const size_t first = piece.find_first_not_of(' ');
        const size_t last = piece.find_last_not_of(' ');
        piece = first == std::string::npos ? std::string() : piece.substr(first, last - first + 1);
    }
    return pieces;
}

// What a value is made of, as operation names (constants K, a row of a constant buffer cb[row]), `depth` steps back.
std::string expression_of(const std::vector<std::string> &lines, const std::map<std::string, size_t> &defined_at,
                          const std::string &value, int depth)
{
    if (value.empty() || value[0] != '%')
        return "K";
    const auto definition = defined_at.find(value);
    if (definition == defined_at.end())
        return "(argument)";
    const std::string &line = lines[definition->second];
    const std::string operation = operation_of(line);
    if (operation.rfind("call @", 0) == 0)
    {
        if (operation.find("@dx.op.cbufferLoadLegacy") != std::string::npos)
        {
            const std::string call = line.substr(0, line.find("  ;"));
            const size_t close = call.rfind(')');
            const size_t comma = call.rfind(',', close);
            const std::string row = call.substr(comma + 2, close - comma - 2);
            return "cb[" + (row.empty() || row[0] == '%' ? std::string("v") : row) + "]";
        }
        return operation.substr(5);
    }
    if (operation == "phi" || operation == "load" || operation == "alloca" || operation == "getelementptr" ||
        depth <= 0)
        return depth <= 0 ? operation + "(..)" : operation;
    const size_t equals = line.find(" = ");
    size_t at = line.find(operation, equals) + operation.size() + 1;
    std::string rest = at < line.size() ? line.substr(at) : std::string();
    const size_t comment = rest.find(';');
    if (comment != std::string::npos)
        rest = rest.substr(0, comment);
    std::vector<std::string> children;
    std::string suffix;
    if (operation == "zext" || operation == "sext" || operation == "trunc" || operation == "bitcast" ||
        operation == "ptrtoint" || operation == "inttoptr")
    {
        const size_t space = rest.find(' ');
        const size_t to = rest.find(" to ");
        children.push_back(rest.substr(space + 1, to - space - 1));
    }
    else
    {
        const std::vector<std::string> pieces = pieces_of(rest);
        if (operation == "extractvalue" && pieces.size() == 2)
        {
            children.push_back(pieces[0].substr(pieces[0].rfind(' ') + 1));
            suffix = "#" + pieces[1];
        }
        else
        {
            for (const std::string &piece : pieces)
                children.push_back(piece.substr(piece.rfind(' ') + 1));
        }
    }
    std::string text = operation + suffix + "(";
    for (size_t c = 0; c < children.size(); ++c)
        text += (c ? ", " : "") + expression_of(lines, defined_at, children[c], depth - 1);
    return text + ")";
}

// The shape of a call line: every value name written %v and every number K, so that only its form shows.
std::string shape_of(const std::string &line)
{
    static const std::regex names(R"(%[-a-zA-Z$._0-9]+|%"[^"]*")");
    static const std::regex numbers(R"(\b(0x[0-9A-Fa-f]+|-?[0-9]+(\.[0-9]+)?(e[-+][0-9]+)?)\b)");
    return std::regex_replace(std::regex_replace(line, names, "%v"), numbers, "K");
}

// The vendor's lane form, the switch of the fork's door (ExCorvus, 2026-12-01; 2026-12-04: "it needs a switch because
// the game expects 1 yes, not 2"): AMD's 64 lanes by default, NVIDIA's 32 when the file
// %LOCALAPPDATA%\whiwhi\lanes-nvidia is there.
unsigned vendor_lanes()
{
    char *base = nullptr;
    size_t length = 0;
    bool nvidia = false;
    if (_dupenv_s(&base, &length, "LOCALAPPDATA") == 0 && base)
    {
        FILE *file = nullptr;
        if (fopen_s(&file, (std::string(base) + "\\whiwhi\\lanes-nvidia").c_str(), "rb") == 0 && file)
        {
            nvidia = true;
            std::fclose(file);
        }
    }
    std::free(base);
    return nvidia ? 32u : 64u;
}

// The shader flags of the module's entry (its properties' tag 0), in hexadecimal; "(none)" without them.
std::string shader_flags_of(const std::string &text)
{
    const Metadata metadata = read_metadata(text);
    std::string flags = "(none)";
    const auto entries = metadata.named.find("dx.entryPoints");
    if (entries != metadata.named.end() && !entries->second.empty())
    {
        const auto entry = metadata.nodes.find(entries->second[0]);
        if (entry != metadata.nodes.end() && entry->second.size() >= 5)
        {
            const auto properties = metadata.nodes.find(entry->second[4]);
            for (size_t p = 0; properties != metadata.nodes.end() && p + 1 < properties->second.size(); p += 2)
            {
                if (number_of(properties->second[p]) == "0")
                {
                    char hex[32];
                    std::snprintf(hex, sizeof(hex), "0x%llx",
                                  static_cast<unsigned long long>(std::stoll(number_of(properties->second[p + 1]))));
                    flags = hex;
                }
            }
        }
    }
    return flags;
}

// One shader in a line ("build.cmd list"): the lane count its note asks, its group size, its resources (SRVs, UAVs,
// CBVs, samplers), the number of instruction lines and the "xbox." functions it calls, with counts. Numbers and names
// only.
std::string list_line(const std::string &text)
{
    std::string line;
    if (text.find("!\"__XBOX_ENABLE_WAVE32\", !\"1\"") != std::string::npos)
        line += "32 lanes asked    ";
    else if (text.find("__XBOX_ENABLE_WAVE32") != std::string::npos)
        line += "32 lanes not asked";
    else
        line += "no lane note      ";
    const Metadata metadata = read_metadata(text);
    std::string group = "?";
    const auto entries = metadata.named.find("dx.entryPoints");
    if (entries != metadata.named.end() && !entries->second.empty())
    {
        const auto entry = metadata.nodes.find(entries->second[0]);
        if (entry != metadata.nodes.end() && entry->second.size() >= 5)
        {
            const auto properties = metadata.nodes.find(entry->second[4]);
            for (size_t p = 0; properties != metadata.nodes.end() && p + 1 < properties->second.size(); p += 2)
            {
                if (number_of(properties->second[p]) != "4")
                    continue;
                const auto threads = metadata.nodes.find(properties->second[p + 1]);
                if (threads == metadata.nodes.end())
                    continue;
                group.clear();
                for (const std::string &n : threads->second)
                    group += (group.empty() ? "" : "x") + number_of(n);
            }
        }
    }
    std::string resources;
    const auto listed = metadata.named.find("dx.resources");
    if (listed != metadata.named.end() && !listed->second.empty())
    {
        const auto lists = metadata.nodes.find(listed->second[0]);
        for (size_t k = 0; lists != metadata.nodes.end() && k < lists->second.size() && k < 4; ++k)
        {
            const auto list = metadata.nodes.find(lists->second[k]);
            resources += (k ? "/" : "") + std::to_string(list == metadata.nodes.end() ? 0 : list->second.size());
        }
    }
    unsigned instructions = 0;
    std::map<std::string, unsigned> called;
    bool inside = false;
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const std::string l = text.substr(start, end - start);
        start = end + 1;
        if (l.rfind("define ", 0) == 0)
            inside = true;
        else if (l == "}")
            inside = false;
        else if (inside && l.rfind("  ", 0) == 0)
        {
            instructions++;
            const size_t at = l.find("@xbox.");
            if (at != std::string::npos)
                called[l.substr(at + 6, l.find('(', at) - at - 6)]++;
        }
    }
    char head[96];
    std::snprintf(head, sizeof(head), "  group %-8s  resources %-9s  %5u lines ", group.c_str(), resources.c_str(),
                  instructions);
    line += head;
    for (const auto &c : called)
        line += " " + c.first + " " + std::to_string(c.second);
    return line;
}

struct MemoryTally
{
    std::map<std::string, unsigned> calls;            // name -> calls
    std::map<std::string, std::set<std::string>> ops; // name -> the values of its first operand
    std::map<std::string, unsigned> constants;        // "name operand k: value" -> calls (after the address)
    std::map<std::string, unsigned> addresses;        // "name: the address made of ..." -> calls
    std::map<std::string, unsigned> values;           // "name: the value made of ..." (stores, atomics) -> calls
    std::map<std::string, unsigned> taken_by;         // "name's result: operation" -> times
    std::map<std::string, unsigned> resources;        // the shader's resources and which functions -> shaders
};

void read_memory_forms(const std::string &text, MemoryTally &tally)
{
    std::vector<std::string> lines;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    std::map<std::string, size_t> defined_at;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (lines[i].rfind("  %", 0) == 0)
        {
            const size_t equals = lines[i].find(" = ");
            if (equals != std::string::npos)
                defined_at[lines[i].substr(2, equals - 2)] = i;
        }
    }
    std::set<std::string> used;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const std::string &line = lines[i];
        const size_t at = line.find("@xbox.");
        if (at == std::string::npos || line.rfind("declare ", 0) == 0)
            continue;
        const size_t open = line.find('(', at);
        const std::string name = line.substr(at + 1, open - at - 1);
        bool memory = false;
        for (const char *known : kMemory)
            memory = memory || name == known;
        if (!memory)
            continue;
        used.insert(name.substr(5));
        tally.calls[name]++;
        const std::vector<std::string> arguments = arguments_at(line, open);
        for (size_t a = 0; a < arguments.size(); ++a)
        {
            std::string type, value;
            type_and_value(arguments[a], type, value);
            if (a == 0)
            {
                tally.ops[name].insert(value);
                continue;
            }
            if (a == 1)
            {
                tally.addresses[name + ": " + type + " " + expression_of(lines, defined_at, value, 7)]++;
                continue;
            }
            const bool is_value = (name.find("store") != std::string::npos && a == 2) ||
                                  (name.find("atomic") != std::string::npos && a == 2);
            if (is_value)
                tally.values[name + ": " + type + " " + expression_of(lines, defined_at, value, 2)]++;
            else
                tally.constants[name + " operand " + std::to_string(a) + " (" + type + "): " +
                                (value.empty() || value[0] != '%' ? value : std::string("a value"))]++;
        }
        const size_t equals = line.find(" = ");
        if (equals != std::string::npos)
        {
            const std::string result = line.substr(line.find('%'), equals - line.find('%'));
            for (size_t u = 0; u < lines.size(); ++u)
            {
                if (u != i && lines[u].rfind("  ", 0) == 0 && names_value(lines[u], result))
                    tally.taken_by[name + "'s result: " + operation_of(lines[u])]++;
            }
        }
    }
    if (!used.empty())
    {
        std::string names;
        for (const std::string &n : used)
            names += (names.empty() ? "" : ", ") + n;
        const std::string listed = list_line(text);
        const size_t resources = listed.find("resources ");
        const std::string counts = resources == std::string::npos ? "?" : listed.substr(resources + 10, 7);
        tally.resources["resources " + counts + " (SRVs/UAVs/CBVs/samplers): " + names]++;
    }
}

// The typed load ("build.cmd typed"), in a shader that calls it: the declaration's types, the shader's resources and
// how its handles are made, and of every call its line, what its value operands are made of, the DXIL operations that
// make its handle, and the lines that read its result, two steps on. Value names are written %v; numbers and DXIL's
// names are kept. `title` says which form of the text this is.
void read_typed_loads(const std::string &text, const char *title)
{
    // Value names; DXIL's own type names (%dx.types.*) are kept.
    static const std::regex value_names(R"(%(?!dx\.types\.)[-a-zA-Z$._0-9]+|%"[^"]*")");
    const auto line_shape = [](const std::string &line) {
        return std::regex_replace(line.substr(0, line.find("  ;")), value_names, "%v");
    };
    std::vector<std::string> lines;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    std::map<std::string, size_t> defined_at;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (lines[i].rfind("  %", 0) == 0)
        {
            const size_t equals = lines[i].find(" = ");
            if (equals != std::string::npos)
                defined_at[lines[i].substr(2, equals - 2)] = i;
        }
    }
    const auto result_of = [](const std::string &line) {
        const size_t equals = line.find(" = ");
        const size_t name = line.find('%');
        return equals == std::string::npos || name > equals ? std::string() : line.substr(name, equals - name);
    };
    std::printf("   %s\n", title);
    for (const std::string &line : lines)
    {
        if (line.rfind("declare ", 0) == 0 && line.find("@xbox.TypedLoad") != std::string::npos)
            std::printf("      declared: %s\n", line_shape(line).c_str());
    }
    const Metadata metadata = read_metadata(text);
    NoteTally resources;
    read_resources(metadata, text, resources);
    for (const auto &r : resources.resources)
        std::printf("      resource: %u x %s\n", r.second, r.first.c_str());
    for (const auto &h : resources.handle_calls)
        std::printf("      handles: %u x %s\n", h.second, h.first.c_str());
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const std::string &line = lines[i];
        const size_t at = line.find("@xbox.TypedLoad");
        if (at == std::string::npos || line.rfind("declare ", 0) == 0)
            continue;
        std::printf("      call: %s\n", line_shape(line).c_str());
        const std::vector<std::string> arguments = arguments_at(line, line.find('(', at));
        for (size_t a = 0; a < arguments.size(); ++a)
        {
            std::string type, value;
            type_and_value(arguments[a], type, value);
            if (value.empty() || value[0] != '%')
                continue;
            std::printf("         operand %zu (%s): %s\n", a, type.c_str(),
                        expression_of(lines, defined_at, value, 6).c_str());
            // The DXIL operations that make it, back through the handles they take.
            std::string current = value;
            for (int depth = 0; depth < 3; ++depth)
            {
                const auto made = defined_at.find(current);
                if (made == defined_at.end() || operation_of(lines[made->second]).rfind("call @dx.op.", 0) != 0)
                    break;
                const std::string &maker = lines[made->second];
                std::printf("            made by: %s\n", line_shape(maker).c_str());
                const size_t handle = maker.find("%dx.types.Handle %");
                if (handle == std::string::npos)
                    break;
                const size_t from = handle + std::strlen("%dx.types.Handle ");
                const size_t end = maker.find_first_of(",)", from);
                current = maker.substr(from, end - from);
            }
        }
        const std::string result = result_of(line);
        if (result.empty())
            continue;
        for (size_t u = 0; u < lines.size(); ++u)
        {
            if (u == i || lines[u].rfind("  ", 0) != 0 || !names_value(lines[u], result))
                continue;
            std::printf("         read by: %s\n", line_shape(lines[u]).c_str());
            const std::string second = result_of(lines[u]);
            if (second.empty())
                continue;
            for (size_t v = 0; v < lines.size(); ++v)
            {
                if (v == u || lines[v].rfind("  ", 0) != 0 || !names_value(lines[v], second))
                    continue;
                std::printf("            then: %s\n", line_shape(lines[v]).c_str());
                const std::string third = result_of(lines[v]);
                if (third.empty())
                    continue;
                std::string next;
                for (size_t x = 0; x < lines.size(); ++x)
                {
                    if (x != v && lines[x].rfind("  ", 0) == 0 && names_value(lines[x], third))
                        next += (next.empty() ? "" : ", ") + operation_of(lines[x]);
                }
                std::printf("               and that is read by: %s\n", next.empty() ? "(nothing)" : next.c_str());
            }
        }
    }
}

void read_xbox_forms(const std::string &text, XboxTally &tally, bool lanes = false)
{
    std::vector<std::string> lines;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    std::map<std::string, std::string> attribute_groups; // "#0" -> "nounwind readnone"
    std::map<std::string, size_t> defined_at;            // "%12" -> its line
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const std::string &line = lines[i];
        if (line.rfind("attributes #", 0) == 0)
        {
            const size_t equals = line.find(" = { ");
            if (equals != std::string::npos)
                attribute_groups[line.substr(11, equals - 11)] = line.substr(equals + 5, line.size() - equals - 7);
        }
        if (line.rfind("  %", 0) == 0)
        {
            const size_t equals = line.find(" = ");
            if (equals != std::string::npos)
                defined_at[line.substr(2, equals - 2)] = i;
        }
    }
    bool halves = false;
    bool any_call = false;
    std::set<std::string> declared;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const std::string &line = lines[i];
        const size_t at = line.find("@xbox.");
        if (at == std::string::npos)
            continue;
        const size_t open = line.find('(', at);
        const std::string name = line.substr(at + 1, open - at - 1);
        if (line.rfind("declare ", 0) == 0)
        {
            // declare <return type> @name(<types>) <attributes>
            std::string signature = name + ": " + line.substr(8, at - 9) + " (";
            const std::vector<std::string> types = arguments_at(line, open);
            for (size_t t = 0; t < types.size(); ++t)
                signature += (t ? ", " : "") + types[t];
            signature += ")";
            size_t close = open;
            for (int depth = 0; close < line.size(); ++close)
            {
                if (line[close] == '(')
                    depth++;
                if (line[close] == ')' && --depth == 0)
                    break;
            }
            std::string rest = close + 1 < line.size() ? line.substr(close + 1) : std::string();
            const size_t group = rest.find('#');
            if (group != std::string::npos)
                rest = rest.substr(0, group) + attribute_groups[rest.substr(group)];
            tally.declarations[signature + rest]++;
            continue;
        }
        bool known_name = false;
        if (lanes)
        {
            for (const char *known : kLanes)
                known_name = known_name || name == known;
        }
        else
        {
            for (const char *known : kArithmetic)
                known_name = known_name || name == known;
        }
        if (!known_name)
            continue;
        any_call = true;
        tally.calls[name]++;
        tally.shapes[shape_of(line)]++;
        halves = halves || name.find("V_PK_") != std::string::npos;
        const std::vector<std::string> arguments = arguments_at(line, open);
        for (size_t a = 0; a < arguments.size(); ++a)
        {
            std::string type, value;
            type_and_value(arguments[a], type, value);
            const std::string place = name + " operand " + std::to_string(a) + " (" + type + ")";
            if (value.empty() || value[0] != '%')
            {
                tally.operands[place + ": " + (value == "undef" ? "undef" : "a constant")]++;
                if (a == 0)
                    tally.ops[name].insert(value);
                else if (lanes && value != "undef")
                {
                    std::string words = name + " operand " + std::to_string(a) + ": " + value;
                    if (name == "xbox.LaneSwizzle.i32" && a == 2 && !value.empty() &&
                        (std::isdigit(static_cast<unsigned char>(value[0])) || value[0] == '-'))
                    {
                        const unsigned long long pattern = static_cast<unsigned long long>(std::stoll(value));
                        words += (pattern & 0x8000) ? " (bit 15 set)"
                                                    : " (and " + std::to_string(pattern & 31) + ", or " +
                                                          std::to_string((pattern >> 5) & 31) + ", xor " +
                                                          std::to_string((pattern >> 10) & 31) + ")";
                    }
                    tally.constants[words]++;
                }
                continue;
            }
            tally.operands[place + ": a value"]++;
            if (type[0] == '{' || type[0] == '<' || lanes)
            {
                const auto definition = defined_at.find(value);
                const std::string maker = definition == defined_at.end() ? std::string("(an argument)")
                                                                         : operation_of(lines[definition->second]);
                tally.made_by[place + ": " + maker]++;
                if (lanes && definition != defined_at.end())
                {
                    // One step further back: what makes the first numbered value the maker reads.
                    static const std::regex numbered(R"(%[0-9]+\b)");
                    const std::string &maker_line = lines[definition->second];
                    const size_t equals_at = maker_line.find(" = ");
                    std::smatch first;
                    const std::string read_part = maker_line.substr(equals_at == std::string::npos ? 0 : equals_at + 3);
                    std::string before = "(no numbered value)";
                    if (std::regex_search(read_part, first, numbered))
                    {
                        const auto behind = defined_at.find(first.str());
                        before = behind == defined_at.end() ? "(an argument)" : operation_of(lines[behind->second]);
                    }
                    tally.value_made_by[place + ": " + maker + " <- " + before]++;
                }
            }
        }
        // What takes the result.
        const size_t equals = line.find(" = ");
        if (equals != std::string::npos)
        {
            const std::string result = line.substr(line.find('%'), equals - line.find('%'));
            for (size_t u = 0; u < lines.size(); ++u)
            {
                if (u != i && lines[u].rfind("  ", 0) == 0 && names_value(lines[u], result))
                    tally.taken_by[name + "'s result: " + operation_of(lines[u])]++;
            }
        }
    }
    if (lanes)
    {
        if (any_call)
        {
            const bool wave32 = text.find("!\"__XBOX_ENABLE_WAVE32\", !\"1\"") != std::string::npos;
            std::string names;
            for (const char *known : kLanes)
            {
                if (text.find(std::string("@") + known + "(i32") != std::string::npos)
                    names += std::string(names.empty() ? "" : ", ") + (known + 5);
            }
            tally.shader_facts[std::string(wave32 ? "32 lanes asked" : "32 lanes not asked") + ", shader flags " +
                               shader_flags_of(text) + ": " + names]++;
        }
        return;
    }
    const bool cndmask = tally.calls.count("xbox.V_CNDMASK_B32") && text.find("@xbox.V_CNDMASK_B32(i32") != std::string::npos;
    if (halves || cndmask)
    {
        const std::string flags = shader_flags_of(text);
        if (halves)
            tally.with_halves["with the packed half forms: shader flags " + flags]++;
        if (cndmask)
            tally.with_halves[std::string("with V_CNDMASK_B32") +
                              (text.find("@xbox.Ballot64(") != std::string::npos ? " and Ballot64" : "") +
                              ": shader flags " + flags]++;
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
    const bool note_only = argc > 1 && std::string(argv[1]) == "--note";
    const bool lanes_only = argc > 1 && std::string(argv[1]) == "--lanes";
    const bool list_only = argc > 1 && std::string(argv[1]) == "--list";
    const bool memory_only = argc > 1 && std::string(argv[1]) == "--memory";
    const bool typed_only = argc > 1 && std::string(argv[1]) == "--typed";
    const bool xbox_only =
        argc > 1 && (std::string(argv[1]) == "--xbox" || lanes_only || list_only || memory_only || typed_only);
    const int library_arg = note_only || xbox_only ? 2 : 1;
    const std::string library = argc > library_arg ? argv[library_arg] : "C:\\whiwhi-alpha\\game\\XboxBvhBuilder.dll";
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
    std::printf("[door] the ray-tracing builder's own DXIL through Microsoft's tools, llvm.copysign.fxd and "
                "module_head_fxd, in memory\n");
    std::printf("   %zu shader container(s) in %s (%zu bytes, read only)\n", containers.size(), library.c_str(),
                bytes.size());

    Microsoft tools;
    if (!load_microsoft(tools))
        return 3;

    if (memory_only)
    {
        MemoryTally memory;
        for (const Container &container : containers)
        {
            IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
            std::string text = disassemble(tools, original);
            release(original);
            read_memory_forms(text, memory);
            std::fill(text.begin(), text.end(), '\0');
            text.clear();
        }
        std::printf("the calls of the twelve functions for memory by address, and the values of their first operand:\n");
        for (const auto &row : memory.calls)
        {
            std::string ops;
            for (const std::string &op : memory.ops[row.first])
                ops += (ops.empty() ? "" : ", ") + op;
            std::printf("   %4u: %s (%s)\n", row.second, row.first.c_str(), ops.c_str());
        }
        std::printf("their operands after the address and the value:\n");
        for (const auto &row : memory.constants)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("what their addresses are made of (operation names; K a constant, cb[n] row n of a constant "
                    "buffer):\n");
        for (const auto &row : memory.addresses)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("what the values stored and the atomics' values are made of:\n");
        for (const auto &row : memory.values)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("what takes their results:\n");
        for (const auto &row : memory.taken_by)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("the shaders with them: their resources and the functions:\n");
        for (const auto &row : memory.resources)
            std::printf("   %3u shader(s): %s\n", row.second, row.first.c_str());
        return 0;
    }

    if (typed_only)
    {
        std::printf("the shaders that call xbox.TypedLoad (value names %%v; numbers and DXIL's names kept):\n");
        unsigned index = 0, found = 0;
        const door::MemoryWindow typed_window;
        for (const Container &container : containers)
        {
            IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
            std::string text = disassemble(tools, original);
            release(original);
            if (text.find("@xbox.TypedLoad") != std::string::npos)
            {
                found++;
                std::printf("   shader %u, %u bytes: %s\n", index, container.size, list_line(text).c_str());
                read_typed_loads(text, "as the installation has it:");
                door::llvm_copysign_fxd(text);
                door::module_head_fxd(text, vendor_lanes());
                door::xbox_arithmetic_fxd(text);
                door::xbox_lane_fxd(text);
                door::xbox_memory_fxd(text, typed_window);
                read_typed_loads(text, "after the door's writers so far (copysign, head, arithmetic, lanes, memory):");
            }
            std::fill(text.begin(), text.end(), '\0');
            text.clear();
            index++;
        }
        std::printf("   %u shader(s)\n", found);
        return 0;
    }

    if (list_only)
    {
        std::printf("the shaders in the library's order: the lane count the note asks, the group size, the resources "
                    "(SRVs/UAVs/CBVs/samplers), the instruction lines, the \"xbox.\" functions called:\n");
        unsigned index = 0;
        for (const Container &container : containers)
        {
            IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
            std::string text = disassemble(tools, original);
            release(original);
            std::printf("   %2u  %6u bytes  %s\n", index++, container.size,
                        text.empty() ? "(no text)" : list_line(text).c_str());
            std::fill(text.begin(), text.end(), '\0');
            text.clear();
        }
        return 0;
    }

    if (xbox_only)
    {
        XboxTally xbox;
        for (const Container &container : containers)
        {
            IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
            std::string text = disassemble(tools, original);
            release(original);
            read_xbox_forms(text, xbox, lanes_only);
            std::fill(text.begin(), text.end(), '\0');
            text.clear();
        }
        std::printf("the declarations of the \"xbox.\" functions (types and attributes):\n");
        for (const auto &row : xbox.declarations)
            std::printf("   %3u shader(s): %s\n", row.second, row.first.c_str());
        if (lanes_only)
        {
            std::printf("the calls of the nine lane functions, and the values of their first operand:\n");
            for (const auto &row : xbox.calls)
            {
                std::string ops;
                for (const std::string &op : xbox.ops[row.first])
                    ops += (ops.empty() ? "" : ", ") + op;
                std::printf("   %4u: %s (%s)\n", row.second, row.first.c_str(), ops.c_str());
            }
            std::printf("their operands:\n");
            for (const auto &row : xbox.operands)
                std::printf("   %4u: %s\n", row.second, row.first.c_str());
            std::printf("their constant operands after the first:\n");
            for (const auto &row : xbox.constants)
                std::printf("   %4u: %s\n", row.second, row.first.c_str());
            std::printf("what makes their value operands (and what makes the first numbered value that reads):\n");
            for (const auto &row : xbox.value_made_by)
                std::printf("   %4u: %s\n", row.second, row.first.c_str());
            std::printf("what takes their results:\n");
            for (const auto &row : xbox.taken_by)
                std::printf("   %4u: %s\n", row.second, row.first.c_str());
            std::printf("the shapes of their calls (names %%v, numbers K):\n");
            for (const auto &row : xbox.shapes)
                std::printf("   %4u: %s\n", row.second, row.first.c_str());
            std::printf("the shaders with lane functions: the lane count asked, the shader flags, the functions:\n");
            for (const auto &row : xbox.shader_facts)
                std::printf("   %3u shader(s): %s\n", row.second, row.first.c_str());
            return 0;
        }
        std::printf("the calls of the eleven arithmetic forms, and the values of their first operand:\n");
        for (const auto &row : xbox.calls)
        {
            std::string ops;
            for (const std::string &op : xbox.ops[row.first])
                ops += (ops.empty() ? "" : ", ") + op;
            std::printf("   %4u: %s (%s)\n", row.second, row.first.c_str(), ops.c_str());
        }
        std::printf("their operands:\n");
        for (const auto &row : xbox.operands)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("what makes their operands of pair types:\n");
        for (const auto &row : xbox.made_by)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("what takes their results:\n");
        for (const auto &row : xbox.taken_by)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("the shapes of their calls (names %%v, numbers K):\n");
        for (const auto &row : xbox.shapes)
            std::printf("   %4u: %s\n", row.second, row.first.c_str());
        std::printf("the shader flags of the shaders with the packed half forms and with V_CNDMASK_B32:\n");
        for (const auto &row : xbox.with_halves)
            std::printf("   %3u shader(s): %s\n", row.second, row.first.c_str());
        return 0;
    }

    if (note_only)
    {
        NoteTally note;
        unsigned disassembled = 0;
        std::map<std::string, unsigned> part_lists;
        for (const Container &container : containers)
        {
            // The container's parts by their four-letter names (the table after the 32-byte header), and sizes.
            std::string parts;
            const uint32_t count = u32(bytes, container.offset + 28);
            for (uint32_t p = 0; p < count; ++p)
            {
                const size_t at = container.offset + u32(bytes, container.offset + 32 + 4 * p);
                parts += (parts.empty() ? "" : " ") + std::string(reinterpret_cast<const char *>(bytes.data() + at), 4);
            }
            part_lists[parts]++;
            IDxcBlob *original = blob_of(tools, bytes.data() + container.offset, container.size);
            std::string text = disassemble(tools, original);
            release(original);
            if (text.empty())
                continue;
            disassembled++;
            read_the_note(text, note);
            std::fill(text.begin(), text.end(), '\0');
            text.clear();
        }
        std::printf("the note 'xbox.compiler.options': in %u of %u texts from Microsoft's disassembler\n",
                    note.with_note, disassembled);
        std::printf("   its shapes:\n");
        for (const auto &shape : note.shapes)
            std::printf("   %3u shader(s): %s\n", shape.second, shape.first.c_str());
        std::printf("   its names:\n");
        for (const auto &name : note.names)
        {
            std::string numbers;
            const auto found = note.numbers.find(name.first);
            if (found != note.numbers.end())
            {
                for (const std::string &number : found->second)
                    numbers += (numbers.empty() ? "" : ", ") + number;
            }
            std::printf("   %3u shader(s): %s%s%s%s\n", name.second, name.first.c_str(),
                        numbers.empty() ? "" : " (the numbers after it: ", numbers.c_str(), numbers.empty() ? "" : ")");
        }
        std::printf("the shader model the modules say:\n");
        for (const auto &model : note.shader_models)
            std::printf("   %3u shader(s): %s\n", model.second, model.first.c_str());
        std::printf("the DXIL version and the validator version the modules say:\n");
        for (const auto &version : note.versions)
            std::printf("   %3u shader(s): %s\n", version.second, version.first.c_str());
        std::printf("the tags of the entry's properties (DXIL's numbers):\n");
        for (const auto &tags : note.entry_tags)
            std::printf("   %3u shader(s): %s\n", tags.second, tags.first.c_str());
        std::printf("the parts of the containers (four-letter names):\n");
        for (const auto &parts : part_lists)
            std::printf("   %3u container(s): %s\n", parts.second, parts.first.c_str());
        std::printf("the named notes of the modules:\n");
        for (const auto &named : note.named)
            std::printf("   %3u shader(s): %s\n", named.second, named.first.c_str());
        std::printf("the resources they declare (class, DXIL's kind, extra tags):\n");
        for (const auto &resource : note.resources)
            std::printf("   %4u: %s\n", resource.second, resource.first.c_str());
        std::printf("how their handles are made:\n");
        for (const auto &call : note.handle_calls)
            std::printf("   %4u call(s): %s\n", call.second, call.first.c_str());
        return 0;
    }

    std::map<std::string, Tally> before, not_assembled, after;
    unsigned valid_before = 0, disassembled = 0, assembled = 0, valid_after = 0;
    unsigned with_copysign = 0, written = 0, not_yet = 0, declarations_removed = 0;
    unsigned targets = 0, with_note = 0, notes_out = 0, wave32 = 0, raised = 0, handles = 0;
    std::map<unsigned, unsigned> lanes, valid_with_lanes; // the lane count written -> shaders
    const unsigned vendor = vendor_lanes();
    std::printf("   the vendor's lane form: %s (%u lanes)%s\n", vendor == 32 ? "NVIDIA" : "AMD", vendor,
                vendor == 32 ? " - the file lanes-nvidia is there"
                             : " - the default; the file lanes-nvidia switches to NVIDIA");
    std::map<std::string, unsigned> head_not_yet; // module_head_fxd's words -> shaders
    std::map<std::string, unsigned> arithmetic_written, arithmetic_not_yet, arithmetic_words;
    unsigned with_arithmetic = 0, pairs_read = 0, pairs_extracted = 0, pair_lines_removed = 0;
    unsigned arithmetic_declarations = 0, wave_flags = 0;
    std::map<std::string, unsigned> lane_written, lane_not_yet, lane_words;
    unsigned with_lanes = 0, ballot_reads = 0, lane_pairs_read = 0, lane_pairs_extracted = 0, lane_lines_removed = 0;
    unsigned lane_declarations = 0, lane_wave_flags = 0, lane_int64_flags = 0;
    std::map<std::string, unsigned> memory_written, memory_not_yet, memory_words;
    unsigned with_memory = 0, results_read = 0, values_read = 0, values_extracted = 0, value_lines_removed = 0;
    unsigned memory_declarations = 0, heap_flags = 0, memory_int64_flags = 0;
    std::map<std::string, unsigned> typed_written, typed_not_yet, typed_words;
    unsigned with_typed = 0, typed_values_read = 0, typed_declarations = 0;
    // For Microsoft's validator only: a window at the base address 0 with its views from the heap's place 0 (the
    // weave says the real ones when it makes a pipeline).
    const door::MemoryWindow window;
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

        const door::HeadFxd head = door::module_head_fxd(text, vendor);
        targets += head.target_written ? 1 : 0;
        with_note += head.note_found ? 1 : 0;
        notes_out += head.note_taken_out ? 1 : 0;
        wave32 += head.wave32_asked ? 1 : 0;
        if (head.lanes_written)
            lanes[head.lanes]++;
        raised += head.model_raised ? 1 : 0;
        handles += head.handles_written;
        for (size_t start = 0; start < head.not_yet.size();)
        {
            const size_t end = head.not_yet.find('\n', start);
            head_not_yet[head.not_yet.substr(start, end - start)]++;
            start = end == std::string::npos ? head.not_yet.size() : end + 1;
        }

        const door::ArithmeticFxd arithmetic = door::xbox_arithmetic_fxd(text);
        with_arithmetic += arithmetic.written.empty() && arithmetic.not_yet.empty() ? 0 : 1;
        for (const auto &n : arithmetic.written)
            arithmetic_written[n.first] += n.second;
        for (const auto &n : arithmetic.not_yet)
            arithmetic_not_yet[n.first] += n.second;
        pairs_read += arithmetic.pairs_read;
        pairs_extracted += arithmetic.pairs_extracted;
        pair_lines_removed += arithmetic.pair_lines_removed;
        arithmetic_declarations += arithmetic.declarations_removed;
        wave_flags += arithmetic.wave_flag_added ? 1 : 0;
        for (size_t start = 0; start < arithmetic.not_yet_words.size();)
        {
            const size_t end = arithmetic.not_yet_words.find('\n', start);
            arithmetic_words[arithmetic.not_yet_words.substr(start, end - start)]++;
            start = end == std::string::npos ? arithmetic.not_yet_words.size() : end + 1;
        }

        const door::LaneFxd lane = door::xbox_lane_fxd(text);
        with_lanes += lane.written.empty() && lane.not_yet.empty() ? 0 : 1;
        for (const auto &n : lane.written)
            lane_written[n.first] += n.second;
        for (const auto &n : lane.not_yet)
            lane_not_yet[n.first] += n.second;
        ballot_reads += lane.ballot_reads;
        lane_pairs_read += lane.pairs_read;
        lane_pairs_extracted += lane.pairs_extracted;
        lane_lines_removed += lane.pair_lines_removed;
        lane_declarations += lane.declarations_removed;
        lane_wave_flags += lane.wave_flag_added ? 1 : 0;
        lane_int64_flags += lane.int64_flag_added ? 1 : 0;
        for (size_t start = 0; start < lane.not_yet_words.size();)
        {
            const size_t end = lane.not_yet_words.find('\n', start);
            lane_words[lane.not_yet_words.substr(start, end - start)]++;
            start = end == std::string::npos ? lane.not_yet_words.size() : end + 1;
        }

        const door::MemoryFxd memory = door::xbox_memory_fxd(text, window);
        with_memory += memory.written.empty() && memory.not_yet.empty() ? 0 : 1;
        for (const auto &n : memory.written)
            memory_written[n.first] += n.second;
        for (const auto &n : memory.not_yet)
            memory_not_yet[n.first] += n.second;
        results_read += memory.results_read;
        values_read += memory.values_read;
        values_extracted += memory.values_extracted;
        value_lines_removed += memory.value_lines_removed;
        memory_declarations += memory.declarations_removed;
        heap_flags += memory.heap_flag_added ? 1 : 0;
        memory_int64_flags += memory.int64_flag_added ? 1 : 0;
        for (size_t start = 0; start < memory.not_yet_words.size();)
        {
            const size_t end = memory.not_yet_words.find('\n', start);
            memory_words[memory.not_yet_words.substr(start, end - start)]++;
            start = end == std::string::npos ? memory.not_yet_words.size() : end + 1;
        }

        const door::TypedFxd typed = door::xbox_typed_fxd(text);
        with_typed += typed.written.empty() && typed.not_yet.empty() ? 0 : 1;
        for (const auto &n : typed.written)
            typed_written[n.first] += n.second;
        for (const auto &n : typed.not_yet)
            typed_not_yet[n.first] += n.second;
        typed_values_read += typed.values_read;
        typed_declarations += typed.declarations_removed;
        for (size_t start = 0; start < typed.not_yet_words.size();)
        {
            const size_t end = typed.not_yet_words.find('\n', start);
            typed_words[typed.not_yet_words.substr(start, end - start)]++;
            start = end == std::string::npos ? typed.not_yet_words.size() : end + 1;
        }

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
        {
            valid_after++;
            if (head.lanes_written)
                valid_with_lanes[head.lanes]++;
        }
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
    std::printf("   module_head_fxd: the target name written in %u; the note taken out in %u of the %u that carry it; "
                "32 lanes asked in %u; the lane count written: 32 in %u, 64 in %u (said as 6.6 in %u); %u handle(s) "
                "made the 6.6 way\n",
                targets, notes_out, with_note, wave32, lanes[32], lanes[64], raised, handles);
    for (const auto &words : head_not_yet)
        std::printf("   not written yet, in %u shader(s): %s\n", words.second, words.first.c_str());
    std::printf("   xbox_arithmetic_fxd, in %u shader(s): pairs read %u, with extractvalue %u; pair lines taken out %u; "
                "declarations taken out %u; the wave operations flag added in %u\n",
                with_arithmetic, pairs_read, pairs_extracted, pair_lines_removed, arithmetic_declarations, wave_flags);
    for (const auto &n : arithmetic_written)
        std::printf("   %4u call(s) of %s written with DXIL's own operations\n", n.second, n.first.c_str());
    for (const auto &n : arithmetic_not_yet)
        std::printf("   %4u call(s) of %s not written yet\n", n.second, n.first.c_str());
    for (const auto &words : arithmetic_words)
        std::printf("   not written yet, in %u shader(s): %s\n", words.second, words.first.c_str());
    std::printf("   xbox_lane_fxd, in %u shader(s): ballot words read %u; pairs read %u, with extractvalue %u; pair lines "
                "taken out %u; declarations taken out %u; the wave operations flag added in %u, the 64-bit operations "
                "flag in %u\n",
                with_lanes, ballot_reads, lane_pairs_read, lane_pairs_extracted, lane_lines_removed, lane_declarations,
                lane_wave_flags, lane_int64_flags);
    for (const auto &n : lane_written)
        std::printf("   %4u call(s) of %s written with DXIL's own wave operations\n", n.second, n.first.c_str());
    for (const auto &n : lane_not_yet)
        std::printf("   %4u call(s) of %s not written yet\n", n.second, n.first.c_str());
    for (const auto &words : lane_words)
        std::printf("   not written yet, in %u shader(s): %s\n", words.second, words.first.c_str());
    std::printf("   xbox_memory_fxd, in %u shader(s): load results read %u; stored values read %u, with extractvalue %u; "
                "value lines taken out %u; declarations taken out %u; the heap flag added in %u, the 64-bit "
                "operations flag in %u\n",
                with_memory, results_read, values_read, values_extracted, value_lines_removed, memory_declarations,
                heap_flags, memory_int64_flags);
    for (const auto &n : memory_written)
        std::printf("   %4u call(s) of %s written with DXIL's own raw buffer operations\n", n.second, n.first.c_str());
    for (const auto &n : memory_not_yet)
        std::printf("   %4u call(s) of %s not written yet\n", n.second, n.first.c_str());
    for (const auto &words : memory_words)
        std::printf("   not written yet, in %u shader(s): %s\n", words.second, words.first.c_str());
    std::printf("   xbox_typed_fxd, in %u shader(s): first values read as the byte %u; declarations taken out %u\n",
                with_typed, typed_values_read, typed_declarations);
    for (const auto &n : typed_written)
        std::printf("   %4u call(s) of %s written with DXIL's own raw buffer load\n", n.second, n.first.c_str());
    for (const auto &n : typed_not_yet)
        std::printf("   %4u call(s) of %s not written yet\n", n.second, n.first.c_str());
    for (const auto &words : typed_words)
        std::printf("   not written yet, in %u shader(s): %s\n", words.second, words.first.c_str());
    std::printf("4. Microsoft's assembler made a container of %u of %u texts\n", assembled, disassembled);
    print_tally("   its messages where it made none, by kind:", not_assembled);
    std::printf("   Microsoft's validator on the written containers: %u valid of %u (with the lane count 32: %u, with "
                "64: %u; said as 6.6)\n",
                valid_after, assembled, valid_with_lanes[32], valid_with_lanes[64]);
    print_tally("   its messages, by kind:", after);
    return 0;
}
