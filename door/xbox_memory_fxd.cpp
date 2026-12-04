// xbox_memory_fxd. See xbox_memory_fxd.hpp.

#include "xbox_memory_fxd.hpp"

#include "fxd_text.hpp"

#include <regex>
#include <set>
#include <utility>
#include <vector>

namespace door
{
namespace
{
using fxd_text::Call;
using fxd_text::kName;
using fxd_text::kOperand;
using fxd_text::names_value;
using fxd_text::starts_with;

enum class Kind
{
    Load,
    Store,
    Add,
    Sub,
    Max,
    Min
};

struct Form
{
    const char *name;
    unsigned op;    // the number of the operation the program's shaders give the function
    Kind kind;
    unsigned words; // the dwords it reads or writes
};

const Form kForms[] = {
    {"xbox.global_load_dword_with_cache", 356, Kind::Load, 1},
    {"xbox.global_load_dwordx2_with_cache", 357, Kind::Load, 2},
    {"xbox.global_load_dwordx3_with_cache", 358, Kind::Load, 3},
    {"xbox.global_load_dwordx4_with_cache", 359, Kind::Load, 4},
    {"xbox.s_load_dword_with_cache", 364, Kind::Load, 1},
    {"xbox.global_store_dword_with_cache", 360, Kind::Store, 1},
    {"xbox.global_store_dwordx3_with_cache", 362, Kind::Store, 3},
    {"xbox.global_store_dwordx4_with_cache", 363, Kind::Store, 4},
    {"xbox.global_atomic_add", 355, Kind::Add, 1},
    {"xbox.global_atomic_sub", 367, Kind::Sub, 1},
    {"xbox.global_atomic_fmax", 369, Kind::Max, 1},
    {"xbox.global_atomic_fmin", 368, Kind::Min, 1},
};

const Form *form_named(const std::string &name)
{
    for (const Form &form : kForms)
    {
        if (name == form.name)
            return &form;
    }
    return nullptr;
}

// The type of n dwords as the program's functions give and take them: i32, or a structure of n i32.
std::string words_type(unsigned n)
{
    if (n == 1)
        return "i32";
    std::string type = "{ i32";
    for (unsigned k = 1; k < n; ++k)
        type += ", i32";
    return type + " }";
}

// Whether a call has the form: its number of the operation, the type it gives and the types of its operands.
bool has_form(const Call &call, const Form &form)
{
    if (call.operands.size() < 3 || call.operands[0].first != "i32" ||
        call.operands[0].second != std::to_string(form.op) || call.operands[1].first != "i64")
        return false;
    switch (form.kind)
    {
    case Kind::Load:
        return call.type == words_type(form.words) && !call.result.empty() && call.operands.size() == 4 &&
               call.operands[2].first == "i32" && call.operands[3].first == "i32";
    case Kind::Store:
        return call.type == "void" && call.operands.size() == 5 && call.operands[2].first == words_type(form.words) &&
               call.operands[3].first == "i32" && call.operands[4].first == "i32";
    case Kind::Add:
    case Kind::Sub:
        return call.type == "i32" && !call.result.empty() && call.operands.size() == 3 &&
               call.operands[2].first == "i32";
    case Kind::Max:
    case Kind::Min:
        return call.type == "float" && !call.result.empty() && call.operands.size() == 3 &&
               call.operands[2].first == "float";
    }
    return false;
}

std::string form_words(const Form &form)
{
    const std::string words = words_type(form.words);
    switch (form.kind)
    {
    case Kind::Load:
        return std::string(form.name) + ": a call in another form than " + words + " (i32 " + std::to_string(form.op) +
               ", i64, i32, i32)";
    case Kind::Store:
        return std::string(form.name) + ": a call in another form than void (i32 " + std::to_string(form.op) +
               ", i64, " + words + ", i32, i32)";
    case Kind::Add:
    case Kind::Sub:
        return std::string(form.name) + ": a call in another form than i32 (i32 " + std::to_string(form.op) +
               ", i64, i32)";
    default:
        return std::string(form.name) + ": a call in another form than float (i32 " + std::to_string(form.op) +
               ", i64, float)";
    }
}

// "<result> = insertvalue { i32, ... } <aggregate>, i32 <element>, <index>".
const std::regex &insert_pattern()
{
    static const std::regex pattern(std::string(R"(^\s*)") + kName + R"( = insertvalue (\{ i32(?:, i32)* \}) )" +
                                    R"((%[-a-zA-Z$._0-9]+|%"[^"]*"|undef|zeroinitializer|)" +
                                    R"(\{ i32 [^,{}]+(?:, i32 [^,{}]+)* \}), i32 )" + kOperand +
                                    R"(, ([0-9]+)\s*(;.*)?$)");
    return pattern;
}

// "<result> = extractvalue { i32, ... } <value>, <index>".
const std::regex &extract_pattern()
{
    static const std::regex pattern(std::string(R"(^(\s*))") + kName + R"( = extractvalue (\{ i32(?:, i32)* \}) )" +
                                    kName + R"(, ([0-9]+)\s*(;.*)?$)");
    return pattern;
}

// The n dwords of a constant ("{ i32 1, i32 2, i32 3 }", zeroinitializer, undef).
bool constant_words(const std::string &value, unsigned n, std::vector<std::string> &words)
{
    words.assign(n, std::string());
    if (value == "undef" || value == "zeroinitializer")
    {
        for (std::string &word : words)
            word = value == "undef" ? "undef" : "0";
        return true;
    }
    if (value.size() < 4 || value.compare(0, 2, "{ ") != 0 || value.compare(value.size() - 2, 2, " }") != 0)
        return false;
    const std::string inner = value.substr(2, value.size() - 4);
    std::vector<std::string> pieces;
    for (size_t start = 0;;)
    {
        const size_t comma = inner.find(", ", start);
        pieces.push_back(inner.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
        if (comma == std::string::npos)
            break;
        start = comma + 2;
    }
    if (pieces.size() != n)
        return false;
    for (unsigned k = 0; k < n; ++k)
    {
        if (!starts_with(pieces[k], "i32 "))
            return false;
        words[k] = pieces[k].substr(4);
    }
    return true;
}

// How a stored value of n dwords is read.
struct WordsRead
{
    std::vector<std::string> words;
    std::vector<size_t> made_by_lines;   // the insertvalue lines it was read from
    std::vector<std::string> read_lines; // the extractvalue lines it is read with
    bool extracted = false;
};

// The n dwords of a stored value: a constant as it is written; a value made by insertvalue from what it was made of;
// any other with extractvalue lines, named `base`.0 to `base`.n-1.
bool read_words(const std::vector<std::string> &body, const std::map<std::string, size_t> &made_at,
                const std::string &value, unsigned n, const std::string &indent, const std::string &base,
                WordsRead &read)
{
    const std::string type = words_type(n);
    if (value.empty())
        return false;
    if (value[0] != '%')
        return constant_words(value, n, read.words);
    read.words.assign(n, std::string());
    std::vector<bool> have(n, false);
    unsigned known = 0;
    std::string current = value;
    for (int depth = 0; depth < 16; ++depth)
    {
        const auto made = made_at.find(current);
        std::smatch link;
        if (made == made_at.end() || !std::regex_match(body[made->second], link, insert_pattern()) ||
            link[2].str() != type)
            break;
        const unsigned long index = std::stoul(link[5].str());
        if (index >= n)
            break;
        if (!have[index])
        {
            read.words[index] = link[4].str();
            have[index] = true;
            known++;
        }
        read.made_by_lines.push_back(made->second);
        if (known == n)
            return true;
        const std::string from = link[3].str();
        if (from[0] == '%')
        {
            current = from;
            continue;
        }
        std::vector<std::string> rest;
        if (!constant_words(from, n, rest))
            break;
        for (unsigned k = 0; k < n; ++k)
        {
            if (!have[k])
                read.words[k] = rest[k];
        }
        return true;
    }
    // Made elsewhere: read with extractvalue.
    read.made_by_lines.clear();
    read.extracted = true;
    for (unsigned k = 0; k < n; ++k)
    {
        read.words[k] = base + "." + std::to_string(k);
        read.read_lines.push_back(indent + read.words[k] + " = extractvalue " + type + " " + value + ", " +
                                  std::to_string(k));
    }
    return true;
}

// Whether the module is said as shader model 6.6 or later, which taking resources from the heap needs.
bool shader_model_66(const std::vector<std::string> &lines)
{
    const size_t named = fxd_text::metadata_line(lines, "!dx.shaderModel");
    if (named == lines.size())
        return false;
    size_t close = 0;
    const std::vector<std::string> nodes = fxd_text::list_operands(lines[named], lines[named].find("!{"), close);
    if (nodes.size() != 1)
        return false;
    const size_t at = fxd_text::metadata_line(lines, nodes[0]);
    if (at == lines.size())
        return false;
    const std::vector<std::string> model = fxd_text::list_operands(lines[at], lines[at].find("!{"), close);
    long long major = 0, minor = 0;
    return model.size() == 3 && starts_with(model[1], "i32 ") && starts_with(model[2], "i32 ") &&
           fxd_text::integer_of(model[1].substr(4), major) && fxd_text::integer_of(model[2].substr(4), minor) &&
           (major > 6 || (major == 6 && minor >= 6));
}

// What one function's writing gives, kept apart until the function holds together.
struct Written
{
    std::map<std::string, unsigned> written;
    std::map<std::string, unsigned> not_yet;
    std::set<std::string> words;
    unsigned results_read = 0;
    unsigned values_read = 0;
    unsigned values_extracted = 0;
    unsigned value_lines_removed = 0;
    std::set<std::string> ops; // DXIL's operations used: "rawBufferLoad.i32", "atomicBinOp.i32", ...
};

// Writes the calls of one function body. True with the body written; false with the body to be kept as it was.
bool write_function(std::vector<std::string> &body, const std::string &module_text, const MemoryWindow &window,
                    unsigned &counter, Written &w)
{
    const std::map<std::string, size_t> made_at = fxd_text::made_at_lines(body);

    // The calls of the twelve, in their forms.
    std::map<size_t, std::pair<const Form *, Call>> calls;
    for (size_t i = 0; i < body.size(); ++i)
    {
        const std::string &line = body[i];
        const size_t at = line.find("@xbox.");
        const size_t open = at == std::string::npos ? std::string::npos : line.find('(', at);
        if (open == std::string::npos || line.find("call ") == std::string::npos)
            continue;
        const std::string name = line.substr(at + 1, open - at - 1);
        const Form *form = form_named(name);
        if (!form)
            continue;
        Call call;
        if (!fxd_text::parse_call(line, call) || call.name != name || !has_form(call, *form))
        {
            w.not_yet[name]++;
            w.words.insert(form_words(*form));
            continue;
        }
        calls[i] = {form, call};
    }

    // A load of two to four dwords is written where every line that reads its result is an extractvalue of one of
    // them.
    std::set<std::string> results;
    for (const auto &entry : calls)
    {
        const Form &form = *entry.second.first;
        if (form.kind != Kind::Load || form.words == 1)
            continue;
        const std::string &result = entry.second.second.result;
        bool readable = true;
        for (size_t j = 0; j < body.size() && readable; ++j)
        {
            if (j == entry.first || !names_value(body[j], result))
                continue;
            std::smatch read;
            readable = std::regex_match(body[j], read, extract_pattern()) && read[4].str() == result &&
                       read[3].str() == words_type(form.words) && std::stoul(read[5].str()) < form.words;
        }
        if (readable)
        {
            results.insert(result);
        }
        else
        {
            w.not_yet[form.name]++;
            w.words.insert(std::string(form.name) + ": a result read otherwise than with extractvalue");
        }
    }

    std::vector<std::vector<std::string>> out(body.size());
    for (size_t i = 0; i < body.size(); ++i)
        out[i].push_back(body[i]);
    std::set<size_t> makers;
    const std::string base = std::to_string(static_cast<long long>(window.base));
    const std::string step = std::to_string(window.step_bits);
    const std::string mask = std::to_string((1ull << window.step_bits) - 1);

    for (const auto &entry : calls)
    {
        const Form &form = *entry.second.first;
        const Call &call = entry.second.second;
        if (form.kind == Kind::Load && form.words > 1 && !results.count(call.result))
            continue;
        const std::string t = fxd_text::temporary_base(
            call.result.empty() ? "%s" + std::to_string(entry.first) : call.result, module_text, counter);
        const std::string &indent = call.indent;
        std::vector<std::string> lines;
        // The metadata the call carries goes onto every one of DXIL's operations written for it.
        const auto put = [&](const std::string &value, const std::string &text) {
            lines.push_back(indent + value + " = " + text + (starts_with(text, "call ") ? call.attachments : ""));
        };

        // A stored value's dwords first: a value in a form not read here leaves the call as it was.
        std::vector<std::string> stored;
        if (form.kind == Kind::Store)
        {
            if (form.words == 1)
            {
                stored.push_back(call.operands[2].second);
            }
            else
            {
                WordsRead read;
                if (!read_words(body, made_at, call.operands[2].second, form.words, indent, t + ".w", read))
                {
                    w.not_yet[form.name]++;
                    w.words.insert(std::string(form.name) + ": a constant value in another form");
                    continue;
                }
                lines.insert(lines.end(), read.read_lines.begin(), read.read_lines.end());
                makers.insert(read.made_by_lines.begin(), read.made_by_lines.end());
                (read.extracted ? w.values_extracted : w.values_read)++;
                stored = read.words;
            }
        }

        // The view and the offset in it.
        const std::string &address = call.operands[1].second;
        put(t + ".d", "sub i64 " + address + ", " + base);
        put(t + ".k", "lshr i64 " + t + ".d, " + step);
        put(t + ".n", "trunc i64 " + t + ".k to i32");
        put(t + ".at", "add i32 " + t + ".n, " + std::to_string(window.first_view));
        put(t + ".lo", "trunc i64 " + t + ".d to i32");
        put(t + ".off", "and i32 " + t + ".lo, " + mask);
        put(t + ".heap", "call %dx.types.Handle @dx.op.createHandleFromHeap(i32 218, i32 " + t +
                             ".at, i1 false, i1 true)");
        put(t + ".view", "call %dx.types.Handle @dx.op.annotateHandle(i32 216, %dx.types.Handle " + t +
                             ".heap, %dx.types.ResourceProperties { i32 4107, i32 0 })");
        const std::string view = "%dx.types.Handle " + t + ".view, i32 " + t + ".off";
        w.ops.insert("createHandleFromHeap");
        w.ops.insert("annotateHandle");

        switch (form.kind)
        {
        case Kind::Load: {
            const std::string load = "call %dx.types.ResRet.i32 @dx.op.rawBufferLoad.i32(i32 139, " + view +
                                     ", i32 undef, i8 " + std::to_string((1u << form.words) - 1) + ", i32 4)";
            if (form.words == 1)
            {
                put(t + ".v", load);
                put(call.result, "extractvalue %dx.types.ResRet.i32 " + t + ".v, 0");
            }
            else
            {
                put(call.result, load);
            }
            w.ops.insert("rawBufferLoad.i32");
            break;
        }
        case Kind::Store: {
            std::string values;
            for (unsigned k = 0; k < 4; ++k)
                values += ", i32 " + (k < stored.size() ? stored[k] : std::string("undef"));
            lines.push_back(indent + "call void @dx.op.rawBufferStore.i32(i32 140, " + view + ", i32 undef" + values +
                            ", i8 " + std::to_string((1u << form.words) - 1) + ", i32 4)" + call.attachments);
            w.ops.insert("rawBufferStore.i32");
            break;
        }
        case Kind::Add:
        case Kind::Sub: {
            std::string value = call.operands[2].second;
            if (form.kind == Kind::Sub)
            {
                put(t + ".neg", "sub i32 0, " + value);
                value = t + ".neg";
            }
            // atomicBinOp: the operation (Add, 0) before the offset.
            put(call.result, "call i32 @dx.op.atomicBinOp.i32(i32 78, %dx.types.Handle " + t + ".view, i32 0, i32 " +
                                 t + ".off, i32 undef, i32 undef, i32 " + value + ")");
            w.ops.insert("atomicBinOp.i32");
            break;
        }
        case Kind::Max:
        case Kind::Min: {
            // On the float's bits: a value with the sign bit clear through IMax (IMin), one with it set through UMin
            // (UMax); the other operation gets a value that changes nothing, and so do both for a NaN.
            const bool max = form.kind == Kind::Max;
            const std::string signed_op = max ? "5" : "4";             // IMax, IMin
            const std::string unsigned_op = max ? "6" : "7";           // UMin, UMax
            const std::string signed_none = max ? "-2147483648" : "2147483647";
            const std::string unsigned_none = max ? "-1" : "0";
            const std::string &value = call.operands[2].second;
            put(t + ".bits", "bitcast float " + value + " to i32");
            put(t + ".nan", "call i1 @dx.op.isSpecialFloat.f32(i32 8, float " + value + ")");
            put(t + ".sign", "icmp slt i32 " + t + ".bits, 0");
            put(t + ".number", "xor i1 " + t + ".nan, true");
            put(t + ".clear", "xor i1 " + t + ".sign, true");
            put(t + ".up", "and i1 " + t + ".clear, " + t + ".number");
            put(t + ".down", "and i1 " + t + ".sign, " + t + ".number");
            put(t + ".sv", "select i1 " + t + ".up, i32 " + t + ".bits, i32 " + signed_none);
            put(t + ".s", "call i32 @dx.op.atomicBinOp.i32(i32 78, %dx.types.Handle " + t + ".view, i32 " + signed_op +
                              ", i32 " + t + ".off, i32 undef, i32 undef, i32 " + t + ".sv)");
            put(t + ".uv", "select i1 " + t + ".down, i32 " + t + ".bits, i32 " + unsigned_none);
            put(t + ".u", "call i32 @dx.op.atomicBinOp.i32(i32 78, %dx.types.Handle " + t + ".view, i32 " +
                              unsigned_op + ", i32 " + t + ".off, i32 undef, i32 undef, i32 " + t + ".uv)");
            put(t + ".old", "select i1 " + t + ".down, i32 " + t + ".u, i32 " + t + ".s");
            put(call.result, "bitcast i32 " + t + ".old to float");
            w.ops.insert("atomicBinOp.i32");
            w.ops.insert("isSpecialFloat.f32");
            break;
        }
        }
        out[entry.first] = lines;
        w.written[form.name]++;
    }

    // The extractvalue lines that read a written load's dwords read DXIL's own ResRet.
    for (size_t j = 0; j < body.size(); ++j)
    {
        std::smatch read;
        if (out[j].size() != 1 || out[j][0] != body[j] || !std::regex_match(body[j], read, extract_pattern()) ||
            !results.count(read[4].str()))
            continue;
        out[j][0] = read[1].str() + read[2].str() + " = extractvalue %dx.types.ResRet.i32 " + read[4].str() + ", " +
                    read[5].str();
        w.results_read++;
    }

    // The insertvalue lines that made the stored values read here, once nothing uses them; then the values are
    // numbered again.
    w.value_lines_removed = fxd_text::remove_unused_makers(out, body, makers);
    std::vector<std::string> written;
    for (const std::vector<std::string> &replacement : out)
        written.insert(written.end(), replacement.begin(), replacement.end());
    if (w.value_lines_removed > 0 && !fxd_text::renumber(written, body))
        return false;
    body.swap(written);
    return true;
}
} // namespace

MemoryFxd xbox_memory_fxd(std::string &module_text, const MemoryWindow &window)
{
    MemoryFxd done;
    std::set<std::string> words;
    std::set<std::string> ops;
    unsigned counter = 0;
    const std::vector<std::string> lines = fxd_text::split_lines(module_text);

    // Resources taken from the heap need shader model 6.6; the window needs a step of 1 to 31 bits.
    const bool model = shader_model_66(lines);
    const bool step = window.step_bits >= 1 && window.step_bits <= 31;
    if (!model || !step)
    {
        for (const std::string &line : lines)
        {
            const size_t at = line.find("@xbox.");
            if (at == std::string::npos || starts_with(line, "declare ") || line.find("call ") == std::string::npos)
                continue;
            const std::string name = line.substr(at + 1, line.find('(', at) - at - 1);
            if (form_named(name))
                done.not_yet[name]++;
        }
        if (!done.not_yet.empty())
            done.not_yet_words = !model ? "the module is said as a shader model before 6.6\n"
                                        : "the window's step is not 1 to 31 bits\n";
        return done;
    }

    // The functions, one by one.
    const std::vector<std::string> out = fxd_text::write_bodies(lines, [&](std::vector<std::string> &body) {
        Written w;
        if (write_function(body, module_text, window, counter, w))
        {
            for (const auto &n : w.written)
                done.written[n.first] += n.second;
            for (const auto &n : w.not_yet)
                done.not_yet[n.first] += n.second;
            words.insert(w.words.begin(), w.words.end());
            done.results_read += w.results_read;
            done.values_read += w.values_read;
            done.values_extracted += w.values_extracted;
            done.value_lines_removed += w.value_lines_removed;
            ops.insert(w.ops.begin(), w.ops.end());
            return true;
        }
        for (const auto &n : w.written)
            done.not_yet[n.first] += n.second;
        for (const auto &n : w.not_yet)
            done.not_yet[n.first] += n.second;
        words.insert("a function whose numbering is not followed here");
        return false;
    });

    // The declarations of the functions no call is left of go, with the comment above them; DXIL's operations used
    // are declared as Microsoft's compiler declares them.
    std::vector<std::string> names;
    for (const Form &form : kForms)
        names.push_back(form.name);
    static const std::pair<const char *, const char *> kDeclarations[] = {
        {"createHandleFromHeap", "declare %dx.types.Handle @dx.op.createHandleFromHeap(i32, i32, i1, i1) nounwind "
                                 "readnone"},
        {"annotateHandle", "declare %dx.types.Handle @dx.op.annotateHandle(i32, %dx.types.Handle, "
                           "%dx.types.ResourceProperties) nounwind readnone"},
        {"rawBufferLoad.i32", "declare %dx.types.ResRet.i32 @dx.op.rawBufferLoad.i32(i32, %dx.types.Handle, i32, i32, "
                              "i8, i32) nounwind readonly"},
        {"rawBufferStore.i32", "declare void @dx.op.rawBufferStore.i32(i32, %dx.types.Handle, i32, i32, i32, i32, i32, "
                               "i32, i8, i32) nounwind"},
        {"atomicBinOp.i32", "declare i32 @dx.op.atomicBinOp.i32(i32, %dx.types.Handle, i32, i32, i32, i32, i32) "
                            "nounwind"},
        {"isSpecialFloat.f32", "declare i1 @dx.op.isSpecialFloat.f32(i32, float) nounwind readnone"},
    };
    std::vector<std::string> needed;
    for (const auto &declaration : kDeclarations)
    {
        if (ops.count(declaration.first))
            needed.push_back(declaration.second);
    }
    std::vector<std::string> kept = fxd_text::settle_declarations(out, names, needed, done.declarations_removed);
    if (ops.count("annotateHandle"))
        kept = fxd_text::with_type(kept, "%dx.types.ResourceProperties = type { i32, i32 }");
    if (ops.count("rawBufferLoad.i32"))
        kept = fxd_text::with_type(kept, "%dx.types.ResRet.i32 = type { i32, i32, i32, i32, i32 }");

    // The shader's flags: resources taken from the heap, and 64-bit operations for the address arithmetic.
    if (ops.count("createHandleFromHeap"))
    {
        uint64_t added = 0;
        if (!fxd_text::set_shader_flags(kept, fxd_text::kHeapIndexingFlag | fxd_text::kInt64OpsFlag, added))
            words.insert("the shader flags: the entry in another shape");
        done.heap_flag_added = (added & fxd_text::kHeapIndexingFlag) != 0;
        done.int64_flag_added = (added & fxd_text::kInt64OpsFlag) != 0;
    }

    for (const std::string &line : words)
        done.not_yet_words += line + "\n";
    module_text = fxd_text::joined_lines(kept);
    return done;
}
} // namespace door
