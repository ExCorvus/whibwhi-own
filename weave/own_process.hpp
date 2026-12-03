// The weave in the program's own process: what is attached when Windows itself starts the program's executable
// with the weave's libraries beside it.
//
// Windows places the executable, connects every library it names and gives each library a start-up moment before
// the program's first instruction. In that moment (the memory library's, xmem_start.cpp) the weave attaches the
// answers it gives itself although Windows has a function of that name: the package drive G:, the window as on
// the console, VirtualFree through the memory library, the network refusals, the newer GameInput - the list in
// console.cpp, the same one the boot tool connects. They are written into the executable's import address table,
// the table Windows itself fills; no instruction of the program is changed. The program's own allocation routines
// are handed to the memory library as the program expects.
#ifndef WHIWHI_WEAVE_OWN_PROCESS_HPP
#define WHIWHI_WEAVE_OWN_PROCESS_HPP

namespace whiwhi::weave {

// Attaches the weave's answers to this process's own program. Writes one line per library to stderr.
void attach_to_own_program();

} // namespace whiwhi::weave

#endif // WHIWHI_WEAVE_OWN_PROCESS_HPP
