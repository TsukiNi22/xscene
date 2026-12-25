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
##  @file CaptureAdapter.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xscene/platform/CaptureAdapter.hpp"
#include "xscene/platform/keep_loaded.hpp"
#include <optional>

_nodiscard bool xscene::platform::CaptureAdapter::available(void)
{
    if (!this->_tried) {
        xscene::platform::keep_loaded("libXi.so.6"); // XInput
        this->_capture = x::desktop::create_capture(this->_error);
        this->_tried = true;
    }
    return this->_capture != nullptr;
}

_nodiscard std::optional<xscene::system::Captured> xscene::platform::CaptureAdapter::next(const std::chrono::milliseconds timeout)
{
    if (!this->available()) return std::nullopt;
    const std::optional<x::desktop::CapturedKey> key = this->_capture->next(timeout);
    if (!key.has_value()) return std::nullopt;
    return xscene::system::Captured{key->code, key->text, key->ctrl, key->alt, key->shift, key->meta};
}
