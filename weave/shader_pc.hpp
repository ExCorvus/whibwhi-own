// The pass that joins the pieces: it takes one decoded console shader program together with what its module and
// container say about it, and writes a PC shader container (shader-model-5.1 tokens, shader_dxbc.*) that does,
// for one pixel or one vertex, what the console program does for one lane of its wave.
//
// How a program is carried over (this project's own design; nothing here decodes hardware state):
//   * One lane. Every machine register the program uses becomes the x component of one PC temporary register:
//     scalar registers (including the two halves of VCC and EXEC), vector registers, the scalar condition (SCC).
//     All temporaries start as zero; EXEC starts with every bit set, as if every lane of the wave were this one.
//   * A write to a vector register happens only while bit 0 of EXEC is set. A compare writes its result ANDed
//     with EXEC into both halves of its mask. Scalar instructions always run.
//   * Control flow comes from shader_emit_flow.*: its items are written one to one (if / else / endif, loop,
//     break, continue, the "next block" variable).
//   * The starting scalar registers the module's first table names come from the program's own root
//     arguments, named as program_layout below says. Loads of descriptors are not carried out as loads: a load
//     through a register that holds a descriptor table's address becomes a fact about the registers it fills
//     ("a texture / constant buffer / buffer / sampler, at place k of root parameter p"); the instruction that
//     later uses those registers is written against register k of space p.
//   * Inputs and outputs follow the links measured on the game's programs (docs/SHADER-TRANSLATOR.md section
//     23 and 26): a pixel program's second interpolation step yields the input at the n-th register (n = the
//     attribute number, counted over the registers of the elements that are not system values) component
//     (channel); a vertex program finds input element r in vector registers 4 + 4r onward and the vertex number
//     in register 0; colour export n goes to the output at register n, position to SV_Position, parameter k to
//     the k-th register of the other outputs.
//
// What the pass refuses, it refuses with a short reason that names the instruction or the fact that is missing,
// so that a count of reasons over the game's programs says what to build next. It never writes a shader it
// cannot stand behind: a program with one instruction it does not cover is not written at all.
//
// Taken to be so, not established (each is also noted where it is used):
//   * a vertex program's call through a register comes back with the inputs in place (the call is skipped);
//   * an input component the element's mask does not have reads as 0, or 1 for the fourth;
//   * float pixel inputs are interpolated with perspective at the pixel centre;
//   * a texture read by a sampling instruction holds float data;
//   * `mad` stands for the fused multiply-add (the PC may or may not fuse), and min / max / saturate treat a
//     not-a-number the way the PC does.
// Read in the PC graphics library's own shader reader (the note in its handler for the conversion): its
// float-to-half conversion is to round toward zero, as the console's packing instruction does. Not run.
#ifndef WHIWHI_WEAVE_SHADER_PC_HPP
#define WHIWHI_WEAVE_SHADER_PC_HPP

#include "shader_dxbc.hpp"
#include "shader_isa.hpp"
#include "shader_program.hpp"
#include "shader_walk.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace whiwhi::weave {

enum class PcStage : std::uint8_t { kPixel, kVertex };

// Where every written shader finds what the console's system hands the console program: the program's own root
// signature, the one its pipeline names. On the console the system puts each root argument in the starting scalar
// registers the shader's module names (its first table: the register, which root parameter, and whether it is
// constants, a buffer's address or a descriptor table's address), and the program loads its descriptors itself
// from the table at that address, by place (the program fills its tables one 32-byte record per place;
// docs/exe-map/DESCRIPTORS.md C.2). Measured (FINDINGS 2026-11-27, game test 02:04): the ranges of the program's
// named root signatures do not say where its shaders' table resources sit; the shaders' own tables do. So the
// written shader names everything by root parameter and place (program_layout):
//   * root constants of parameter p: constant buffer b0 of register space p, word n = the n-th constant;
//   * a buffer whose address is root parameter p: b0 (a constant buffer) or t0 (a buffer) of space p;
//   * the resource at place k of the descriptor table of parameter p: register k of space p (b, t or s by what
//     it is), place k = the word offset the module gives, over the 8 words of a 32-byte record (a sampler's
//     table: over the 4 words of a 16-byte sampler, the size the program's sampler loads read).
// The weave makes, for each root signature the program creates, the PC one with the same parameters in the same
// order whose tables give each register space one range of each kind from register 0 (d3d12_xs.cpp, device
// slot 16), so the program's root arguments are passed on as they are.
namespace program_layout {
// Place k of a descriptor table, from a word offset inside it.
constexpr std::uint32_t kRecordWords = 8;
constexpr std::uint32_t kSamplerWords = 4;
}  // namespace program_layout

constexpr std::uint32_t kPcNoRootParameter = 0xFFFFFFFFu;

enum class PcBindingKind : std::uint8_t {
    kConstantBuffer,  // root constants, a root constant buffer, or a constant buffer in a table
    kTexture,         // a texture in a table
    kRawBuffer,       // a buffer in a table, or a root buffer
    kSampler,         // a sampler in a sampler table
};

const char* pc_binding_kind_name(PcBindingKind kind);

// One resource the written shader declares, with what a root signature builder needs to give it its place.
struct PcBinding {
    PcBindingKind kind = PcBindingKind::kTexture;
    std::uint32_t id = 0;               // the declaration's number within its class (CBn, Tn, Sn)
    std::uint32_t shader_register = 0;  // the first register declared
    std::uint32_t space = 0;            // the root parameter's number (program_layout)
    bool unbounded = false;             // the declared range has no upper end (not used by program_layout)
    std::uint32_t root_parameter = kPcNoRootParameter;  // the program's root parameter number
    std::uint32_t scalar_register = 0;  // the machine register the program reaches it through
    std::uint32_t offset_words = 0;     // its place inside the descriptor table, in 32-bit words
    std::uint32_t values = 0;           // root constants: how many 32-bit values (0 for any other buffer)
    bool root_constants = false;        // kConstantBuffer: the root parameter is root constants
    std::uint32_t dimension = 0;        // kTexture: the dxbc::ResourceDimension number
    bool indexed = false;               // kConstantBuffer: some read takes its 16-byte element at run time
};

// One instruction of the written program, as given to the container writer. Kept so that a test can run it.
struct PcInstruction {
    dxbc::Opcode opcode = dxbc::Opcode::kNop;
    dxbc::InstructionFlags flags;
    std::vector<dxbc::Operand> operands;
};

// A vertex program that fetches its inputs itself (the program's finished code, handed over without a container:
// docs/exe-map/GRAPHICS-CALLS.md, device slot 57). Measured on the program's own code (FINDINGS 2026-11-29): a pair
// of starting scalar registers holds the address of a table of 16-byte vertex-buffer records; the program loads
// one record and reads each input element from it by element number (the vertex number plus a starting scalar
// register) and the element's byte offset inside one vertex. The PC's own input stage does exactly that fetch from
// the pipeline's input layout, so the written shader takes each such read from the input register of the layout
// element at that buffer and offset (ExCorvus, 2026-11-29: the fetch is handed to the PC's input stage).
// Taken to be so: the starting register added to the vertex number is the draw's first vertex, which the PC's
// input stage adds by itself; it reads as 0 here.
struct PcVertexFetchElement {
    std::uint32_t buffer = 0;          // which vertex buffer: its record's number in the table
    std::uint32_t byte_offset = 0;     // inside one vertex
    std::uint32_t components = 0;      // how many the layout's format has (1 to 4)
    bool words = false;                // the format's components are 32-bit words (an untyped read sees the same bits)
    std::uint32_t input_register = 0;  // the written shader's input register for it
};

struct PcVertexFetch {
    std::uint32_t table_register = 0;         // the first of the two scalar registers holding the table's address
    std::uint32_t first_vertex_register = 0;  // the scalar register the program adds to the vertex number
    std::vector<PcVertexFetchElement> elements;
};

// One read the written shader took from the input stage, for the caller to check against the layout.
struct PcFetched {
    std::uint32_t input_register = 0;
    std::uint32_t components = 0;   // how many the program read
    bool typed = false;             // read with a format of the graphics chip's own
    std::uint32_t data_format = 0;  // that format's number (typed only)
};

// A sampler the program puts together itself in four scalar registers and samples with (its sampler comes from no
// table). Noted for measuring: what last wrote each of the four words, and the word when it is a constant.
struct PcCodeSampler {
    std::uint32_t words[4] = {};
    // For each word: 'w' a one-word move of a constant; 'l' the lower half of a two-word move of a constant; 'h'
    // the upper half of such a move (the word given is the constant moved: how the upper half is filled is not
    // established); 'i' the value the register started with; 's' different writes on different ways; 'o' another
    // instruction (its format and number are in other_format / other_opcode).
    char how[4] = {'?', '?', '?', '?'};
    std::uint16_t other_format[4] = {};
    std::uint16_t other_opcode[4] = {};
    // All four words are constants the code itself gives (an upper half counts when the constant's top bit is
    // clear: zeros and the sign fill it alike, and the word given is then 0).
    bool constant = false;
    // The sampler register the written shader names it by, in PcShaderInput::code_sampler_space; -1 when the
    // shader was not written against it.
    std::int32_t pc_register = -1;
};

struct PcShaderInput {
    PcStage stage = PcStage::kPixel;
    const DecodedShader* program = nullptr;        // required
    const ModuleTables* tables = nullptr;          // the module's two tables; may be null (a program with no resources)
    const Signature* inputs = nullptr;             // the container's input elements; may be null (none)
    const Signature* outputs = nullptr;            // the container's output elements; may be null (none)
    const DeclaredResources* declared = nullptr;   // the resources the container declares; may be null (none)
    const PcVertexFetch* fetch = nullptr;          // a vertex program that fetches its inputs itself; null otherwise
    // A sampler the program puts together itself from constants in its code (measured, FINDINGS 2026-11-29: the
    // console's shader compiler writes a fixed sampler of the root signature the shader was compiled against into
    // the code as the graphics chip's four sampler words, and the root signature a pipeline names at run time
    // mostly does not carry it). With a register space given here, a sample with such a sampler is written against
    // sampler register k of that space, k counting the shader's different code samplers (PcShader::code_samplers
    // says which words each is); the caller gives the PC a sampler of those settings there. kPcNoRootParameter:
    // such a sample is refused, as before.
    std::uint32_t code_sampler_space = kPcNoRootParameter;
    // Pixel program: bit n set = the pipeline takes attribute n from one vertex without interpolating (finished
    // code's fixed state says so, attribute by attribute); the input is declared constant.
    std::uint32_t flat_attributes = 0;
};

struct PcShader {
    bool ok = false;
    std::string reason;                    // why nothing was written
    std::vector<std::uint8_t> container;   // the PC shader container
    std::vector<PcBinding> bindings;
    std::vector<PcInstruction> listing;    // the program in the container, in order
    std::uint32_t temps = 0;
    // Where each machine register lives: register number -> temporary register (its x component). Scalar
    // numbers are the instruction set's own (106 / 107 VCC, 124 M0, 126 / 127 EXEC).
    std::map<std::uint32_t, std::uint32_t> scalar_temp;
    std::map<std::uint32_t, std::uint32_t> vector_temp;
    std::uint32_t condition_temp = 0;      // SCC: not zero means set
    std::size_t console_instructions = 0;  // instructions of the console program that were carried over or skipped
    std::vector<PcFetched> fetched;        // the reads taken from the input stage (PcShaderInput::fetch)
    // The samplers the program put together itself, one for each such sample met (also filled when the shader was
    // refused: it is a note about the program, not part of the written shader).
    std::vector<PcCodeSampler> code_samplers;
};

PcShader write_pc_shader(const PcShaderInput& input);

// The instructions the pass covers, for a test that checks each number against its public name.
struct PcCovered {
    WalkFormat format;
    std::uint16_t opcode;
    const char* name;
};
const PcCovered* pc_covered_instructions(std::size_t* count);

} // namespace whiwhi::weave

#endif // WHIWHI_WEAVE_SHADER_PC_HPP
