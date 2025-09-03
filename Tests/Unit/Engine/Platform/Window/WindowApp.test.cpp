#include <Windows.h>
#include <gtest/gtest.h>

import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import <memory>;
import <string>;


namespace windowAppTest
{
  struct FWindowTest : public testing::Test
  { };

  TEST_F(FWindowTest, defaultTitle)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(800, 600);
    //when
    String str1("DxEngine");
    String str2(pWindow->getTitle());

    // then
    EXPECT_EQ(str1, str2);
  }

  TEST_F(FWindowTest, setTitle)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    pWindow->setTitle("New Title");

    // then
    EXPECT_EQ("New Title", pWindow->getTitle());
  }

  TEST_F(FWindowTest, windowDimensions)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // then
    EXPECT_EQ(800, pWindow->windowWidth());
    EXPECT_EQ(600, pWindow->windowHeight());
  }

  TEST_F(FWindowTest, processMessagesNoMessages)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    auto result = wnd::CWindow::processMessages();

    // then
    EXPECT_FALSE(result.has_value()); // No messages to process
  }

  TEST_F(FWindowTest, getWindowHandle)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    HWND hwnd = pWindow->getHwnd();

    // then
    EXPECT_NE(nullptr, hwnd); // Ensure the handle is valid
  }
  
}