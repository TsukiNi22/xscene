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
##  @file GlobalRecording.hpp

File Description:
##  What is typed in any window, as the steps of a macro
\**************************************************************/

#ifndef XSCENE_GLOBALRECORDING_H
    #define XSCENE_GLOBALRECORDING_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                 // _nodiscard
    #include "xscene/core/system/ICapture.hpp" // xscene::system::ICapture, Captured
    #include "xscene/core/system/IDesktop.hpp" // xscene::system::IDesktop
    #include "xscene/core/macro/Recorder.hpp"  // xscene::macro::Recorder, Clock
    #include <string_view>                     // std::string_view
    #include <string>                          // std::string
    #include <vector>                          // std::vector

namespace xscene::macro { // namespace start

//----------------------------------------------------------------//
/* CLASS */
/*
 * Each key is given to the recorder with the application it went to. What is typed in a window of xscene is left
 * out. The stop combination ends the recording and is not part of it
*/
class GlobalRecording {
    private:
        xscene::system::ICapture& _capture;
        xscene::system::IDesktop& _desktop;
        xscene::macro::Recorder& _recorder;
        std::vector<std::string> _stop; // names of the stop combination, sorted
        xscene::macro::Clock _now;
        std::chrono::steady_clock::time_point _last; // of the last key
        bool _started = false;

        // ---------- Pre-Function -------- //
        _nodiscard std::string focused_(void); // application of the focused window, "" = unknown
        void record_(const xscene::system::Captured& key, const std::vector<std::string>& names);
    public:
        // ---------- Pre-Function -------- //
        // The keys waiting, at most this time for the first one. False: the stop combination, or the capture failed
        _nodiscard bool poll(const std::chrono::milliseconds timeout);

        // ---------- Constructor --------- //
        // Throws InvalidArgument when the stop combination is not one, or nothing can be captured
        GlobalRecording(xscene::system::ICapture& capture, xscene::system::IDesktop& desktop, xscene::macro::Recorder& recorder,
            std::string_view stop, xscene::macro::Clock now = std::chrono::steady_clock::now);
};

} // namespace end

#endif /* XSCENE_GLOBALRECORDING_H */
