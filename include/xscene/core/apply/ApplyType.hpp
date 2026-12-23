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
##  @file ApplyType.hpp

File Description:
##  Types of the loading of a scene: what was done for each of its items
\**************************************************************/

#ifndef XSCENE_APPLYTYPE_H
    #define XSCENE_APPLYTYPE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <functional>      // std::function
    #include <algorithm>       // std::ranges::none_of
    #include <cstdint>         // std::uint64_t
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <chrono>          // std::chrono::milliseconds

namespace xscene::apply { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Sleep = std::function<void(const std::chrono::milliseconds)>;

//----------------------------------------------------------------//
/* ENUM */
enum class ItemStatus {
    Planned, // dry run
    Done,
    Skipped, // nothing to do
    Failed,
};

//----------------------------------------------------------------//
/* STRUCT */
struct ItemReport {
    std::string label; // "app org.mozilla.firefox", "terminal 1"
    xscene::apply::ItemStatus status = xscene::apply::ItemStatus::Done;
    std::string detail; // why, or what differs from the scene
};

// What a load started, remembered to close it later
struct Opened {
    std::string label;
    std::vector<long long> pids;
    std::vector<std::uint64_t> windows;
    std::string session; // tmux
};

struct LoadReport {
    std::vector<xscene::apply::ItemReport> items;
    std::vector<xscene::apply::Opened> opened;
    _nodiscard inline bool ok(void) const {return std::ranges::none_of(this->items, [](const xscene::apply::ItemReport& item) {return item.status == xscene::apply::ItemStatus::Failed;});};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard inline std::string_view status_name(const xscene::apply::ItemStatus status)
{
    switch (status) {
        case xscene::apply::ItemStatus::Planned: return "planned";
        case xscene::apply::ItemStatus::Done:    return "done";
        case xscene::apply::ItemStatus::Skipped: return "skipped";
        case xscene::apply::ItemStatus::Failed:  break;
    }
    return "failed";
}

} // namespace end

#endif /* XSCENE_APPLYTYPE_H */
