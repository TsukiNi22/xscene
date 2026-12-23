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
##  @file IStartup.hpp

File Description:
##  What the system starts with the session, and how it is turned off
\**************************************************************/

#ifndef XSCENE_ISTARTUP_H
    #define XSCENE_ISTARTUP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xscene::startup { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Entry {
    std::string id;
    std::string name;
    std::string command;
    bool enabled = true;
    bool system = false; // installed for every user
    bool disabledHere = false; // by xscene: "restore" puts it back
};

// Result of the restore of one entry
struct Change {
    std::string id;
    bool done = false;
    std::string detail; // why not
};

//----------------------------------------------------------------//
/* CLASS */
// Entries are never deleted: they are disabled by an override, which restore() removes
class IStartup {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<xscene::startup::Entry> list(void) const = 0;
        // false: disabled already, nothing done. Throws for an unknown entry or a refused write
        virtual bool disable(const std::string& id) = 0;
        // Only what disable() did, and only while nothing else changed it. Throws
        virtual void enable(const std::string& id) = 0;
        _nodiscard virtual std::vector<xscene::startup::Change> restore(void) = 0; // everything disable() did

        // ----------- Destructor --------- //
        virtual ~IStartup() = default;
};

} // namespace end

#endif /* XSCENE_ISTARTUP_H */
