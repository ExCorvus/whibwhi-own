// xbox_arithmetic_fxd. See xbox_arithmetic_fxd.hpp.

#include "xbox_arithmetic_fxd.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <regex>
#include <set>
#include <utility>
#include <vector>

namespace door
{
namespace
{
enum class Kind
{
    MinF,
    MaxF,
    MedF,
    MinU,
    MaxU,
    MedU,
    Bfi,
    AlignByte,
    CndMask,
    PkMin,
    PkMax
};

struct Form
{
    const char *name;
    unsigned op; // the number of the operation the program's shaders give the function
    Kind kind;
};

const Form kForms[] = {
    {"xbox.Min3_F32", 8, Kind::MinF},           {"xbox.Max3_F32", 9, Kind::MaxF},
    {"xbox.Med3_F32", 10, Kind::MedF},          {"xbox.Min3_U32", 14, Kind::MinU},
    {"xbox.Max3_U32", 15, Kind::MaxU},          {"xbox.Med3_U32", 16, Kind::MedU},
    {"xbox.BFI", 23, Kind::Bfi},                {"xbox.V_ALIGNBYTE_B32", 332, Kind::AlignByte},
    {"xbox.V_CNDMASK_B32", 170, Kind::CndMask}, {"xbox.V_PK_MIN_F16", 223, Kind::PkMin},
    {"xbox.V_PK_MAX_F16", 224, Kind::PkMax},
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

// DXIL's operations used here, with DXIL's numbers, as Microsoft's compiler writes them.
constexpr unsigned kFMax = 35;
constexpr unsigned kFMin = 36;
constexpr unsigned kUMax = 39;
constexpr unsigned kUMin = 40;

// A value's name; an operand as LLVM's text writes it (a value, a global, or a constant without commas or
// parentheses); a pair operand (a value, or a constant pair).
const char *const kName = R"((%[-a-zA-Z$._0-9]+|%"[^"]*"))";
const char *const kOperand = R"((%[-a-zA-Z$._0-9]+|%"[^"]*"|@[-a-zA-Z$._0-9]+|[-+a-zA-Z0-9$._]+))";
const char *const kPair = R"((%[-a-zA-Z$._0-9]+|%"[^"]*"|zeroinitializer|undef|)"
                          R"(\{ (?:i32|half) [-+a-zA-Z0-9$._]+, (?:i32|half) [-+a-zA-Z0-9$._]+ \}))";
// The metadata a call carries after it, such as HLSL's precise (", !dx.precise !12").
const char *const kAttachments = R"(((?:, ![-a-zA-Z$._0-9]+ ![0-9]+)*))";

// "<result> = call <float|i32> @xbox.<name>(i32 <op>, <type> a, <type> b, <type> c)", with what may follow.
const std::regex &three_pattern()
{
    static const std::regex pattern(std::string(R"(^(\s*))") + kName +
                                    R"( = (?:tail |notail )?call (float|i32) @(xbox\.[A-Za-z0-9_]+)\(i32 ([0-9]+), )" +
                                    R"((float|i32) )" + kOperand + R"(, (float|i32) )" + kOperand +
                                    R"(, (float|i32) )" + kOperand + R"(\)(?: #[0-9]+)?)" + kAttachments +
                                    R"(\s*(;.*)?$)");
    return pattern;
}

// "<result> = call <i32|{ half, half }> @xbox.<name>(i32 <op>, <pair type> a, <pair type> b)".
const std::regex &pair_pattern()
{
    static const std::regex pattern(
        std::string(R"(^(\s*))") + kName +
        R"( = (?:tail |notail )?call (i32|\{ half, half \}) @(xbox\.[A-Za-z0-9_]+)\(i32 ([0-9]+), )" +
        R"((\{ i32, i32 \}|\{ half, half \}) )" + kPair + R"(, (\{ i32, i32 \}|\{ half, half \}) )" + kPair +
        R"(\)(?: #[0-9]+)?)" + kAttachments + R"(\s*(;.*)?$)");
    return pattern;
}

// "<result> = insertvalue { T, T } <pair>, T <element>, <index>".
const std::regex &insert_pattern()
{
    static const std::regex pattern(std::string(R"(^\s*)") + kName +
                                    R"( = insertvalue \{ (i32|half), (i32|half) \} )" + kPair + R"(, (i32|half) )" +
                                    kOperand + R"(, ([01])\s*(;.*)?$)");
    return pattern;
}

// "<result> = extractvalue { T, T } <pair>, <index>".
const std::regex &extract_pattern()
{
    static const std::regex pattern(std::string(R"(^\s*)") + kName +
                                    R"( = extractvalue \{ (i32|half), (i32|half) \} )" + kName +
                                    R"(, ([01])\s*(;.*)?$)");
    return pattern;
}

std::vector<std::string> split_lines(const std::string &text)
{
    std::vector<std::string> lines;
    std::string line;
    for (const char c : text)
    {
        if (c == '\n')
        {
            lines.push_back(line);
            line.clear();
        }
        else if (c != '\r')
        {
            line += c;
        }
    }
    if (!line.empty())
        lines.push_back(line);
    return lines;
}

bool starts_with(const std::string &s, const char *prefix)
{
    return s.compare(0, std::strlen(prefix), prefix) == 0;
}

bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

bool is_name_char(char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '$' || c == '.' || c == '_';
}

// Whether `name` stands in the line as a whole value name.
bool names_value(const std::string &line, const std::string &name)
{
    size_t at = 0;
    while ((at = line.find(name, at)) != std::string::npos)
    {
        const size_t after = at + name.size();
        if (after >= line.size() || !is_name_char(line[after]))
            return true;
        at = after;
    }
    return false;
}

// The line with every whole value name `name` written as `with`.
std::string renamed(const std::string &line, const std::string &name, const std::string &with)
{
    std::string out;
    size_t from = 0;
    size_t at = 0;
    while ((at = line.find(name, from)) != std::string::npos)
    {
        const size_t after = at + name.size();
        out += line.substr(from, at - from);
        out += (after < line.size() && is_name_char(line[after])) ? name : with;
        from = after;
    }
    return out + line.substr(from);
}

// The name of the value a line makes ("  %12 = ..." -> "%12"), or nothing.
std::string made_by(const std::string &line)
{
    const size_t first = line.find_first_not_of(' ');
    if (first == std::string::npos || line[first] != '%')
        return std::string();
    const size_t equals = line.find(" = ", first);
    return equals == std::string::npos ? std::string() : line.substr(first, equals - first);
}

std::string binary(const std::string &type, unsigned op, const std::string &a, const std::string &b)
{
    const std::string overload = type == "float" ? "f32" : (type == "half" ? "f16" : "i32");
    return "call " + type + " @dx.op.binary." + overload + "(i32 " + std::to_string(op) + ", " + type + " " + a + ", " +
           type + " " + b + ")";
}

// The two elements of a constant pair ("{ i32 5, i32 7 }", zeroinitializer, undef).
bool constant_elements(const std::string &pair, const std::string &type, std::string elements[2])
{
    if (pair == "undef")
    {
        elements[0] = elements[1] = "undef";
        return true;
    }
    if (pair == "zeroinitializer")
    {
        elements[0] = elements[1] = type == "half" ? "0xH0000" : "0";
        return true;
    }
    static const std::regex constant(R"(^\{ (i32|half) ([-+a-zA-Z0-9$._]+), (i32|half) ([-+a-zA-Z0-9$._]+) \}$)");
    std::smatch match;
    if (!std::regex_match(pair, match, constant) || match[1].str() != type || match[3].str() != type)
        return false;
    elements[0] = match[2].str();
    elements[1] = match[4].str();
    return true;
}

// How a pair operand is read.
struct PairRead
{
    std::string elements[2];
    std::vector<size_t> made_by_lines;   // the insertvalue lines it was read from
    std::vector<std::string> read_lines; // the extractvalue lines it is read with
    bool extracted = false;
};

// What one function's writing gives, kept apart until the function holds together.
struct Written
{
    std::map<std::string, unsigned> written;
    std::map<std::string, unsigned> not_yet;
    std::set<std::string> words;
    unsigned pairs_read = 0;
    unsigned pairs_extracted = 0;
    unsigned pair_lines_removed = 0;
    std::set<std::string> ops; // DXIL's operations used: "binary.f32", "isSpecialFloat.f32", ...
};

// The numbers of a body's unnamed blocks and values in their order, the entry block's 0 included when it has no
// name; false when a line has a form not followed here.
bool numbers_in(const std::vector<std::string> &lines, std::vector<unsigned long> &numbers)
{
    numbers.clear();
    bool first = true;
    for (const std::string &line : lines)
    {
        const size_t start = line.find_first_not_of(' ');
        if (start == std::string::npos)
            continue;
        const size_t colon = line.find(':');
        const bool label = start == 0 && line[0] != ';' && colon != std::string::npos &&
                           (line.find(' ') == std::string::npos || colon < line.find(' '));
        if (first)
        {
            first = false;
            if (!label)
                numbers.push_back(0);
        }
        if (starts_with(line, "; <label>:"))
        {
            size_t end = 10;
            while (end < line.size() && is_digit(line[end]))
                ++end;
            if (end == 10)
                return false;
            numbers.push_back(std::stoul(line.substr(10, end - 10)));
            continue;
        }
        if (label)
        {
            if (is_digit(line[0]))
                return false; // a numbered label written out
            continue;
        }
        if (line[start] == '%' && start + 1 < line.size() && is_digit(line[start + 1]))
        {
            size_t end = start + 1;
            while (end < line.size() && is_digit(line[end]))
                ++end;
            if (line.compare(end, 3, " = ") == 0)
                numbers.push_back(std::stoul(line.substr(start + 1, end - start - 1)));
        }
    }
    return true;
}

// The line with its numbered values written with their new numbers; `ok` turns false for a number without one.
std::string renumbered(const std::string &line, const std::map<unsigned long, unsigned long> &numbers, bool &ok)
{
    std::string out;
    size_t i = 0;
    while (i < line.size())
    {
        if (line[i] == '%' && i + 1 < line.size() && line[i + 1] == '"')
        {
            const size_t end = line.find('"', i + 2);
            const size_t stop = end == std::string::npos ? line.size() : end + 1;
            out += line.substr(i, stop - i);
            i = stop;
            continue;
        }
        if (line[i] == '%' && i + 1 < line.size() && is_digit(line[i + 1]))
        {
            size_t end = i + 1;
            while (end < line.size() && is_digit(line[end]))
                ++end;
            if (end < line.size() && is_name_char(line[end]))
            {
                out += line.substr(i, end - i);
                i = end;
                continue;
            }
            const auto found = numbers.find(std::stoul(line.substr(i + 1, end - i - 1)));
            if (found == numbers.end())
            {
                ok = false;
                return line;
            }
            out += "%" + std::to_string(found->second);
            i = end;
            continue;
        }
        out += line[i];
        ++i;
    }
    return out;
}

// Numbers the unnamed blocks and values of a written body again, in their order, as LLVM's text needs them. False
// when the original body's numbering is not LLVM's own, or a removed value is still named.
bool renumber(std::vector<std::string> &lines, const std::vector<std::string> &original)
{
    std::vector<unsigned long> before;
    std::vector<unsigned long> after;
    if (!numbers_in(original, before) || !numbers_in(lines, after))
        return false;
    for (size_t i = 0; i < before.size(); ++i)
    {
        if (before[i] != i)
            return false;
    }
    std::map<unsigned long, unsigned long> numbers;
    for (size_t i = 0; i < after.size(); ++i)
    {
        if (i > 0 && after[i] <= after[i - 1])
            return false;
        numbers[after[i]] = static_cast<unsigned long>(i);
    }
    for (std::string &line : lines)
    {
        std::string head;
        std::string rest = line;
        if (starts_with(line, "; <label>:"))
        {
            size_t end = 10;
            while (end < line.size() && is_digit(line[end]))
                ++end;
            const auto block = numbers.find(std::stoul(line.substr(10, end - 10)));
            if (block == numbers.end())
                return false;
            head = "; <label>:" + std::to_string(block->second);
            rest = line.substr(end);
        }
        bool ok = true;
        line = head + renumbered(rest, numbers, ok);
        if (!ok)
            return false;
    }
    return true;
}

// Writes the calls of one function body. True with the body written; false with the body to be kept as it was.
bool write_function(std::vector<std::string> &body, const std::string &module_text, unsigned &counter, Written &w)
{
    std::map<std::string, size_t> made_at;
    for (size_t i = 0; i < body.size(); ++i)
    {
        const std::string made = made_by(body[i]);
        if (!made.empty())
            made_at[made] = i;
    }

    // The elements of a pair operand.
    std::map<std::string, std::pair<std::string, std::string>> halves; // a written V_PK result -> its halves
    const auto read_pair = [&](const std::string &pair, const std::string &type, const std::string &indent,
                               const std::string &base, PairRead &read) {
        if (pair[0] != '%')
            return constant_elements(pair, type, read.elements);
        const auto written_halves = halves.find(pair);
        if (written_halves != halves.end())
        {
            read.elements[0] = written_halves->second.first;
            read.elements[1] = written_halves->second.second;
            return true;
        }
        // Made by insertvalue: followed back to where both elements are known.
        bool have[2] = {false, false};
        std::string current = pair;
        for (int depth = 0; depth < 8; ++depth)
        {
            const auto made = made_at.find(current);
            std::smatch link;
            if (made == made_at.end() || !std::regex_match(body[made->second], link, insert_pattern()) ||
                link[2].str() != type || link[3].str() != type || link[5].str() != type)
                break;
            const int index = link[7].str() == "1" ? 1 : 0;
            if (!have[index])
            {
                read.elements[index] = link[6].str();
                have[index] = true;
            }
            read.made_by_lines.push_back(made->second);
            const std::string from = link[4].str();
            if (have[0] && have[1])
                return true;
            if (from[0] == '%')
            {
                current = from;
                continue;
            }
            std::string rest[2];
            if (!constant_elements(from, type, rest))
                break;
            for (int k = 0; k < 2; ++k)
            {
                if (!have[k])
                    read.elements[k] = rest[k];
            }
            return true;
        }
        // Made elsewhere: read with extractvalue.
        read.made_by_lines.clear();
        read.extracted = true;
        for (int k = 0; k < 2; ++k)
        {
            read.elements[k] = base + "." + std::to_string(k);
            read.read_lines.push_back(indent + read.elements[k] + " = extractvalue { " + type + ", " + type + " } " +
                                      pair + ", " + std::to_string(k));
        }
        return true;
    };

    std::vector<std::vector<std::string>> out(body.size());
    for (size_t i = 0; i < body.size(); ++i)
        out[i].push_back(body[i]);
    struct PackedResult
    {
        size_t line;
        std::string indent;
        std::string base;
    };
    std::map<std::string, PackedResult> packed; // a written V_PK result -> where it was made
    std::set<size_t> pair_makers;
    bool lane_index = false;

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
        const bool pairs = form->kind == Kind::CndMask || form->kind == Kind::PkMin || form->kind == Kind::PkMax;
        std::smatch call;
        if (!std::regex_match(line, call, pairs ? pair_pattern() : three_pattern()) || call[4].str() != name ||
            std::stoul(call[5].str()) != form->op)
        {
            w.not_yet[name]++;
            w.words.insert(name + ": a call in another form than (i32 " + std::to_string(form->op) +
                           ", the three values or the two pairs)");
            continue;
        }
        const std::string indent = call[1].str();
        const std::string result = call[2].str();
        std::string t = result[1] != '"' ? "%fxd." + result.substr(1) : "%fxd.q" + std::to_string(counter);
        if (module_text.find(t + ".") != std::string::npos)
            t += ".c" + std::to_string(counter);
        counter++;
        std::vector<std::string> lines;
        // The metadata the call carries (HLSL's precise) goes onto every one of DXIL's operations written for it, as
        // Microsoft's compiler marks them.
        const std::string attachments = call[pairs ? 10 : 12].str();
        const auto put = [&](const std::string &value, const std::string &text) {
            lines.push_back(indent + value + " = " + text + (starts_with(text, "call ") ? attachments : ""));
        };

        if (!pairs)
        {
            const bool is_float = form->kind == Kind::MinF || form->kind == Kind::MaxF || form->kind == Kind::MedF;
            const std::string type = is_float ? "float" : "i32";
            if (call[3].str() != type || call[6].str() != type || call[8].str() != type || call[10].str() != type)
            {
                w.not_yet[name]++;
                w.words.insert(name + ": a call with other types");
                continue;
            }
            const std::string a = call[7].str();
            const std::string b = call[9].str();
            const std::string c = call[11].str();
            switch (form->kind)
            {
            case Kind::MinF:
            case Kind::MaxF:
            case Kind::MinU:
            case Kind::MaxU: {
                const bool is_min = form->kind == Kind::MinF || form->kind == Kind::MinU;
                const unsigned op = is_float ? (is_min ? kFMin : kFMax) : (is_min ? kUMin : kUMax);
                put(t + ".ab", binary(type, op, a, b));
                put(result, binary(type, op, t + ".ab", c));
                w.ops.insert(is_float ? "binary.f32" : "binary.i32");
                break;
            }
            case Kind::MedF: {
                // V_MED3_F32: with a NaN among the three, their minimum. Otherwise AMD's definition compares the
                // largest of the three bit for bit with a, then with b, and takes the larger of the other two: the
                // middle one in the order FMin and FMax keep (-0 below +0), which is what FMax of FMin(a, b) and
                // FMin(FMax(a, b), c) gives, with denormals treated as FMin and FMax treat them.
                put(t + ".na", "call i1 @dx.op.isSpecialFloat.f32(i32 8, float " + a + ")");
                put(t + ".nb", "call i1 @dx.op.isSpecialFloat.f32(i32 8, float " + b + ")");
                put(t + ".nc", "call i1 @dx.op.isSpecialFloat.f32(i32 8, float " + c + ")");
                put(t + ".nab", "or i1 " + t + ".na, " + t + ".nb");
                put(t + ".nan", "or i1 " + t + ".nab, " + t + ".nc");
                put(t + ".minab", binary("float", kFMin, a, b));
                put(t + ".min3", binary("float", kFMin, t + ".minab", c));
                put(t + ".maxab", binary("float", kFMax, a, b));
                put(t + ".mid", binary("float", kFMin, t + ".maxab", c));
                put(t + ".med", binary("float", kFMax, t + ".minab", t + ".mid"));
                put(result, "select i1 " + t + ".nan, float " + t + ".min3, float " + t + ".med");
                w.ops.insert("binary.f32");
                w.ops.insert("isSpecialFloat.f32");
                break;
            }
            case Kind::MedU: {
                put(t + ".lo", binary("i32", kUMin, a, b));
                put(t + ".hi", binary("i32", kUMax, a, b));
                put(t + ".mid", binary("i32", kUMin, t + ".hi", c));
                put(result, binary("i32", kUMax, t + ".lo", t + ".mid"));
                w.ops.insert("binary.i32");
                break;
            }
            case Kind::Bfi: {
                // a is the mask.
                put(t + ".in", "and i32 " + a + ", " + b);
                put(t + ".not", "xor i32 " + a + ", -1");
                put(t + ".out", "and i32 " + t + ".not, " + c);
                put(result, "or i32 " + t + ".in, " + t + ".out");
                break;
            }
            case Kind::AlignByte: {
                // a is the high dword, b the low dword, the low two bits of c the shift in bytes.
                put(t + ".n", "and i32 " + c + ", 3");
                put(t + ".bits", "shl i32 " + t + ".n, 3");
                put(t + ".low", "lshr i32 " + b + ", " + t + ".bits");
                put(t + ".back", "sub i32 32, " + t + ".bits");
                put(t + ".left", "and i32 " + t + ".back, 31");
                put(t + ".high", "shl i32 " + a + ", " + t + ".left");
                put(t + ".join", "or i32 " + t + ".low, " + t + ".high");
                put(t + ".zero", "icmp eq i32 " + t + ".n, 0");
                put(result, "select i1 " + t + ".zero, i32 " + b + ", i32 " + t + ".join");
                break;
            }
            default:
                break;
            }
        }
        else
        {
            const bool cndmask = form->kind == Kind::CndMask;
            const std::string type = cndmask ? "i32" : "half";
            const std::string pair_type = "{ " + type + ", " + type + " }";
            PairRead first;
            PairRead second;
            if (call[3].str() != (cndmask ? "i32" : pair_type) || call[6].str() != pair_type ||
                call[8].str() != pair_type ||
                !read_pair(call[7].str(), type, indent, t + (cndmask ? ".m" : ".a"), first) ||
                !read_pair(call[9].str(), type, indent, t + (cndmask ? ".v" : ".b"), second))
            {
                w.not_yet[name]++;
                w.words.insert(name + ": a call with other types, or a constant pair in another form");
                continue;
            }
            for (const PairRead *read : {&first, &second})
            {
                lines.insert(lines.end(), read->read_lines.begin(), read->read_lines.end());
                pair_makers.insert(read->made_by_lines.begin(), read->made_by_lines.end());
                (read->extracted ? w.pairs_extracted : w.pairs_read)++;
            }
            if (cndmask)
            {
                // The lane's bit of the 64-bit mask {low, high}; the second value where it is set.
                put(t + ".lane", "call i32 @dx.op.waveGetLaneIndex(i32 111)");
                put(t + ".low", "icmp ult i32 " + t + ".lane, 32");
                put(t + ".word", "select i1 " + t + ".low, i32 " + first.elements[0] + ", i32 " + first.elements[1]);
                put(t + ".shift", "and i32 " + t + ".lane, 31");
                put(t + ".bits", "lshr i32 " + t + ".word, " + t + ".shift");
                put(t + ".bit", "and i32 " + t + ".bits, 1");
                put(t + ".set", "icmp ne i32 " + t + ".bit, 0");
                put(result,
                    "select i1 " + t + ".set, i32 " + second.elements[1] + ", i32 " + second.elements[0]);
                lane_index = true;
            }
            else
            {
                const unsigned op = form->kind == Kind::PkMin ? kFMin : kFMax;
                put(t + ".0", binary("half", op, first.elements[0], second.elements[0]));
                put(t + ".1", binary("half", op, first.elements[1], second.elements[1]));
                halves[result] = {t + ".0", t + ".1"};
                packed[result] = {i, indent, t};
                w.ops.insert("binary.f16");
            }
        }
        out[i] = lines;
        w.written[name]++;
    }
    if (lane_index)
        w.ops.insert("waveGetLaneIndex");

    // A written V_PK result: read with extractvalue, it is read from its halves; with any other use, it is made
    // again from them.
    std::map<std::string, std::string> renames;
    for (const auto &result : packed)
    {
        bool needed = false;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (i == result.second.line)
                continue;
            bool reads_it = false;
            bool names_it = false;
            for (const std::string &line : out[i])
                names_it = names_it || names_value(line, result.first);
            if (!names_it)
                continue;
            std::smatch read;
            if (out[i].size() == 1 && out[i][0] == body[i] &&
                std::regex_match(body[i], read, extract_pattern()) && read[4].str() == result.first &&
                read[2].str() == "half" && read[3].str() == "half")
            {
                renames[read[1].str()] = read[5].str() == "1" ? halves[result.first].second : halves[result.first].first;
                reads_it = true;
            }
            if (reads_it)
            {
                out[i].clear();
                w.pair_lines_removed++;
            }
            else
            {
                needed = true;
            }
        }
        if (needed)
        {
            const PackedResult &made = result.second;
            out[made.line].push_back(made.indent + made.base + ".p = insertvalue { half, half } undef, half " +
                                     halves[result.first].first + ", 0");
            out[made.line].push_back(made.indent + result.first + " = insertvalue { half, half } " + made.base +
                                     ".p, half " + halves[result.first].second + ", 1");
        }
    }
    for (std::vector<std::string> &replacement : out)
    {
        for (std::string &line : replacement)
        {
            for (const auto &rename : renames)
                line = renamed(line, rename.first, rename.second);
        }
    }

    // The insertvalue lines that made the pairs read here, once nothing uses them.
    for (bool changed = true; changed;)
    {
        changed = false;
        for (const size_t maker : pair_makers)
        {
            if (out[maker].empty())
                continue;
            const std::string made = made_by(body[maker]);
            bool used = false;
            for (size_t i = 0; i < out.size() && !used; ++i)
            {
                if (i == maker)
                    continue;
                for (const std::string &line : out[i])
                    used = used || names_value(line, made);
            }
            if (!used)
            {
                out[maker].clear();
                w.pair_lines_removed++;
                changed = true;
            }
        }
    }

    std::vector<std::string> written;
    for (const std::vector<std::string> &replacement : out)
        written.insert(written.end(), replacement.begin(), replacement.end());
    if (!renumber(written, body))
        return false;
    body.swap(written);
    return true;
}

// The operands of the metadata list "!{" ... "}" at `open`, split at the commas of the list's own level.
std::vector<std::string> list_operands(const std::string &line, size_t open, size_t &close)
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
            in_string = c != '"';
            continue;
        }
        if (c == '"')
        {
            in_string = true;
            current += c;
            continue;
        }
        if (c == '}' && depth == 0)
        {
            close = i;
            break;
        }
        if (c == '{' || c == '(' || c == '<' || c == '[')
            depth++;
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

// The line that defines metadata `name` ("!12", "!dx.entryPoints"), or the end.
size_t metadata_line(const std::vector<std::string> &lines, const std::string &name)
{
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (lines[i].compare(0, name.size() + 3, name + " = ") == 0)
            return i;
    }
    return lines.size();
}

std::string joined(const std::vector<std::string> &operands)
{
    std::string text;
    for (size_t i = 0; i < operands.size(); ++i)
        text += (i ? ", " : "") + operands[i];
    return text;
}

// DXIL's wave operations flag, bit 19 of the shader flags (the entry's property tag 0), set in a properties node of
// its own. False when the entry has another shape.
bool set_wave_flag(std::vector<std::string> &lines, bool &added)
{
    const size_t named = metadata_line(lines, "!dx.entryPoints");
    if (named == lines.size())
        return false;
    size_t close = 0;
    const std::vector<std::string> entries = list_operands(lines[named], lines[named].find("!{"), close);
    if (entries.size() != 1)
        return false;
    const size_t entry_at = metadata_line(lines, entries[0]);
    if (entry_at == lines.size())
        return false;
    const std::string entry_line = lines[entry_at];
    const size_t entry_open = entry_line.find("!{");
    size_t entry_close = 0;
    std::vector<std::string> entry = list_operands(entry_line, entry_open, entry_close);
    if (entry.size() != 5 || entry_close == std::string::npos)
        return false;
    std::vector<std::string> properties;
    if (entry[4] != "null")
    {
        const size_t at = metadata_line(lines, entry[4]);
        if (at == lines.size())
            return false;
        properties = list_operands(lines[at], lines[at].find("!{"), close);
    }
    bool found = false;
    for (size_t k = 0; k + 1 < properties.size(); k += 2)
    {
        if (properties[k] != "i32 0")
            continue;
        if (!starts_with(properties[k + 1], "i64 "))
            return false;
        const unsigned long long flags = std::stoull(properties[k + 1].substr(4));
        if (flags & (1ull << 19))
            return true;
        properties[k + 1] = "i64 " + std::to_string(flags | (1ull << 19));
        found = true;
    }
    if (!found)
        properties.insert(properties.begin(), {"i32 0", "i64 " + std::to_string(1ull << 19)});
    unsigned long next = 0;
    for (const std::string &line : lines)
    {
        if (line.size() > 1 && line[0] == '!' && is_digit(line[1]))
            next = std::max(next, std::stoul(line.substr(1)) + 1);
    }
    lines.push_back("!" + std::to_string(next) + " = !{" + joined(properties) + "}");
    entry[4] = "!" + std::to_string(next);
    lines[entry_at] = entry_line.substr(0, entry_open) + "!{" + joined(entry) + "}" + entry_line.substr(entry_close + 1);
    added = true;
    return true;
}
} // namespace

ArithmeticFxd xbox_arithmetic_fxd(std::string &module_text)
{
    ArithmeticFxd done;
    const std::vector<std::string> lines = split_lines(module_text);
    std::vector<std::string> out;
    std::set<std::string> words;
    std::set<std::string> ops;
    unsigned counter = 0;

    // The functions, one by one.
    for (size_t i = 0; i < lines.size(); ++i)
    {
        out.push_back(lines[i]);
        if (!starts_with(lines[i], "define ") || lines[i].back() != '{')
            continue;
        size_t end = i + 1;
        while (end < lines.size() && lines[end] != "}")
            ++end;
        std::vector<std::string> body(lines.begin() + static_cast<std::ptrdiff_t>(i + 1),
                                      lines.begin() + static_cast<std::ptrdiff_t>(end));
        const std::vector<std::string> original = body;
        Written w;
        if (write_function(body, module_text, counter, w))
        {
            for (const auto &n : w.written)
                done.written[n.first] += n.second;
            for (const auto &n : w.not_yet)
                done.not_yet[n.first] += n.second;
            words.insert(w.words.begin(), w.words.end());
            done.pairs_read += w.pairs_read;
            done.pairs_extracted += w.pairs_extracted;
            done.pair_lines_removed += w.pair_lines_removed;
            ops.insert(w.ops.begin(), w.ops.end());
        }
        else
        {
            body = original;
            for (const auto &n : w.written)
                done.not_yet[n.first] += n.second;
            for (const auto &n : w.not_yet)
                done.not_yet[n.first] += n.second;
            words.insert("a function whose numbering is not followed here");
        }
        out.insert(out.end(), body.begin(), body.end());
        i = end - 1;
    }

    // The declarations of the functions no call is left of go, with the comment above them; DXIL's operations used
    // are declared.
    std::vector<bool> keep(out.size(), true);
    for (const Form &form : kForms)
    {
        const std::string callee = std::string("@") + form.name + "(";
        bool called = false;
        size_t declared = out.size();
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (out[i].find(callee) == std::string::npos)
                continue;
            if (starts_with(out[i], "declare "))
                declared = i;
            else
                called = true;
        }
        if (called || declared == out.size())
            continue;
        keep[declared] = false;
        if (declared > 0 && starts_with(out[declared - 1], "; Function Attrs:"))
            keep[declared - 1] = false;
        done.declarations_removed++;
    }
    static const std::pair<const char *, const char *> kDeclarations[] = {
        {"binary.f32", "declare float @dx.op.binary.f32(i32, float, float) nounwind readnone"},
        {"binary.i32", "declare i32 @dx.op.binary.i32(i32, i32, i32) nounwind readnone"},
        {"binary.f16", "declare half @dx.op.binary.f16(i32, half, half) nounwind readnone"},
        {"isSpecialFloat.f32", "declare i1 @dx.op.isSpecialFloat.f32(i32, float) nounwind readnone"},
        {"waveGetLaneIndex", "declare i32 @dx.op.waveGetLaneIndex(i32) nounwind readonly"},
    };
    std::vector<std::string> declarations;
    for (const auto &declaration : kDeclarations)
    {
        if (!ops.count(declaration.first))
            continue;
        const std::string callee = std::string("@dx.op.") + declaration.first + "(";
        bool declared = false;
        for (const std::string &line : out)
            declared = declared || (starts_with(line, "declare ") && line.find(callee) != std::string::npos);
        if (!declared)
            declarations.push_back(declaration.second);
    }
    std::vector<std::string> kept;
    size_t last_declaration = std::string::npos;
    for (size_t i = 0; i < out.size(); ++i)
    {
        if (!keep[i])
            continue;
        kept.push_back(out[i]);
        if (starts_with(out[i], "declare "))
            last_declaration = kept.size() - 1;
    }
    if (!declarations.empty())
    {
        std::vector<std::string> added;
        for (const std::string &declaration : declarations)
        {
            added.push_back("");
            added.push_back(declaration);
        }
        const size_t at = last_declaration == std::string::npos ? kept.size() : last_declaration + 1;
        kept.insert(kept.begin() + static_cast<std::ptrdiff_t>(at), added.begin(), added.end());
    }

    // The lane number is one of DXIL's wave operations: the shader's flags say so.
    if (ops.count("waveGetLaneIndex") && !set_wave_flag(kept, done.wave_flag_added))
        words.insert("the wave operations flag: the entry in another shape");

    for (const std::string &line : words)
        done.not_yet_words += line + "\n";
    std::string text;
    for (const std::string &line : kept)
    {
        text += line;
        text += '\n';
    }
    module_text.swap(text);
    return done;
}
} // namespace door
