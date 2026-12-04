// llvm.copysign.fxd. See llvm_copysign_fxd.hpp.

#include "llvm_copysign_fxd.hpp"

#include <regex>
#include <vector>

namespace door
{
namespace
{
// One operand as LLVM's text writes it: a local value (%12, %name, %"a name"), a global (@name), or a constant
// written without commas or parentheses (1.000000e+00, 0x7FF8000000000000, undef).
const char *const kOperand = R"((%[-a-zA-Z$._0-9]+|%"[^"]*"|@[-a-zA-Z$._0-9]+|[-+a-zA-Z0-9$._]+))";

// "<result> = call float @llvm.copysign.f32(float <magnitude>, float <sign>)", with what LLVM may write around it:
// a tail marker, fast-math flags, and after the call its attributes, metadata or a comment.
const std::regex &call_pattern()
{
    static const std::regex pattern(std::string(R"(^(\s*)(%[-a-zA-Z$._0-9]+|%"[^"]*") = )") +
                                    R"((?:tail |musttail |notail )?call )" +
                                    R"((?:(?:fast|nnan|ninf|nsz|arcp|contract|afn|reassoc) )*)" +
                                    R"(float @llvm\.copysign\.f32\(float )" + kOperand + R"(, float )" + kOperand +
                                    R"(\)(.*)$)");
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

bool is_declaration(const std::string &line)
{
    return line.compare(0, 8, "declare ") == 0;
}

// The names of the five values this function adds for one call: taken from the call's own result (%12 gives
// %fxd.12.m and so on), so that numbered values keep their order; a quoted result, or a name already in the text,
// gets a counted one.
std::string temporaries_for(const std::string &result, unsigned counter, const std::string &text)
{
    std::string base = (result.size() > 1 && result[1] != '"') ? "%fxd." + result.substr(1)
                                                                 : "%fxd.q" + std::to_string(counter);
    if (text.find(base + ".") != std::string::npos)
        base += ".c" + std::to_string(counter);
    return base;
}
} // namespace

CopysignFxd llvm_copysign_fxd(std::string &module_text)
{
    CopysignFxd done;
    const std::vector<std::string> lines = split_lines(module_text);
    std::vector<std::string> out;
    out.reserve(lines.size());

    unsigned counter = 0;
    for (const std::string &line : lines)
    {
        if (line.find("@llvm.copysign.") == std::string::npos || is_declaration(line))
        {
            out.push_back(line);
            continue;
        }

        std::smatch call;
        if (!std::regex_match(line, call, call_pattern()))
        {
            done.not_yet++;
            done.not_yet_lines += line + "\n";
            out.push_back(line);
            continue;
        }

        const std::string indent = call[1].str();
        const std::string result = call[2].str();
        const std::string magnitude = call[3].str();
        const std::string sign = call[4].str();
        const std::string t = temporaries_for(result, counter++, module_text);

        // The magnitude's bits without the sign bit, the sign bit of the second value, joined: copysign.
        out.push_back(indent + t + ".m = bitcast float " + magnitude + " to i32");
        out.push_back(indent + t + ".s = bitcast float " + sign + " to i32");
        out.push_back(indent + t + ".a = and i32 " + t + ".m, 2147483647");
        out.push_back(indent + t + ".b = and i32 " + t + ".s, -2147483648");
        out.push_back(indent + t + ".o = or i32 " + t + ".a, " + t + ".b");
        out.push_back(indent + result + " = bitcast i32 " + t + ".o to float");
        done.written++;
    }

    // The declaration goes once no call of llvm.copysign.f32 is left, with the comment Microsoft's disassembler
    // writes above it.
    bool still_called = false;
    for (const std::string &line : out)
    {
        if (!is_declaration(line) && line.find("@llvm.copysign.f32(") != std::string::npos)
            still_called = true;
    }
    if (!still_called)
    {
        std::vector<std::string> kept;
        kept.reserve(out.size());
        for (const std::string &line : out)
        {
            if (is_declaration(line) && line.find("@llvm.copysign.f32(") != std::string::npos)
            {
                if (!kept.empty() && kept.back().compare(0, 17, "; Function Attrs:") == 0)
                    kept.pop_back();
                done.declaration_removed = true;
                continue;
            }
            kept.push_back(line);
        }
        out.swap(kept);
    }

    std::string text;
    for (const std::string &line : out)
    {
        text += line;
        text += '\n';
    }
    module_text.swap(text);
    return done;
}
} // namespace door
