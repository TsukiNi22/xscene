/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Step.hpp

File Description:
##  One step of a written macro, as typed in a scene
\**************************************************************/

#ifndef XSCENE_STEP_H
    #define XSCENE_STEP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <chrono>          // std::chrono::milliseconds

namespace xscene::macro { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class StepKind {
    Keys,   // "ctrl+l", "enter"
    Text,   // "text:..."
    Wait,   // "wait:500ms", "wait:2s"
    Window, // "window:<application or part of the title>"
    Run,    // "run:<command>"
    Secret, // "secret:<name>", read in the keyring of the system
};

//----------------------------------------------------------------//
/* STRUCT */
struct Step {
    xscene::macro::StepKind kind = xscene::macro::StepKind::Keys;
    std::vector<std::string> keys; // names of a combination, in the order they are pressed
    std::string value; // text, window, command or name of the secret
    std::chrono::milliseconds wait{0};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Throws InvalidArgument: what is not understood is never typed as it is
_nodiscard xscene::macro::Step parse_step(std::string_view step);

// KeyboardEvent.code of a key named in a combination, "" = a character, placed by the keyboard layout
_nodiscard std::string key_code(std::string_view name);

// The name a combination uses for this KeyboardEvent.code, "" = a character
_nodiscard std::string key_name(std::string_view code);

// What the user is told of a recorded "secret:" step: how to store its value, or (Windows) that it is not played
_nodiscard std::string secret_hint(const std::string& name, const bool windows);

} // namespace end

#endif /* XSCENE_STEP_H */
