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
##  @file texts.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xscene/ui/gui/texts.hpp"
#include <gtest/gtest.h>
#include <string>

TEST(GuiTexts, EveryKeyHasBothLanguages)
{
    const x::design::Texts english = xscene::ui::gui::gui_texts(x::design::Language::En);
    const x::design::Texts french = xscene::ui::gui::gui_texts(x::design::Language::Fr);

    for (const char* key: {"gui.title", "gui.load", "gui.snapshot", "gui.review.title", "gui.busy", "gui.running", "action.cancel"}) {
        EXPECT_TRUE(english.has(key)) << key;
        EXPECT_TRUE(french.has(key)) << key;
    }
    EXPECT_EQ(english.get("gui.loaded", {{"name", "work"}}), "work loaded");
    EXPECT_EQ(french.get("gui.loaded", {{"name", "work"}}), "work chargée");
}
