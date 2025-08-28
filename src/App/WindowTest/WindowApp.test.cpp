#include <Windows.h>
#include <gtest/gtest.h>

import MWindowApp;
import <memory>;
import <string>;


namespace windowAppTest
{
  struct FWindowTest : public testing::Test
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);
  };

  TEST_F(FWindowTest, defaultTitle)
  {
    //when
    std::string str1("DxEngine");
    std::string str2(pWindow->getTitle());

    // then
    EXPECT_EQ(str1, str2);
  }

  TEST_F(FWindowTest, setTitle)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    pWindow->setTitle("New Title");

    // then
    EXPECT_EQ("New Title", pWindow->getTitle());
  }

  TEST_F(FWindowTest, windowDimensions)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // then
    EXPECT_EQ(800, pWindow->windowWidth());
    EXPECT_EQ(600, pWindow->windowHeight());
  }

  TEST_F(FWindowTest, processMessagesNoMessages)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    auto result = wnd::CWindow::processMessages();

    // then
    EXPECT_FALSE(result.has_value()); // No messages to process
  }

  TEST_F(FWindowTest, getWindowHandle)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    HWND hwnd = pWindow->getHwnd();

    // then
    EXPECT_NE(nullptr, hwnd); // Ensure the handle is valid
  }

  TEST_F(FWindowTest, windowClassInstance)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // when
    HINSTANCE instance    = pWindow->getWindowInstance();
    const CHAR* className = pWindow->getWindowName();

    // then
    EXPECT_NE(nullptr, instance);        // Ensure the instance is valid
    EXPECT_STREQ("DxEngine", className); // Ensure the class name matches
  }

  TEST_F(FWindowTest, windowCreation)
  {
    std::unique_ptr<wnd::CWindow> pWindow = std::make_unique<wnd::CWindow>(800, 600);

    // Ensure the pWindow is created successfully
    HWND hwnd = pWindow->getHwnd();
    EXPECT_NE(nullptr, hwnd);

    // Check if the pWindow class is registered
    WNDCLASS wc;
    EXPECT_TRUE(GetClassInfo(pWindow->getWindowInstance(), pWindow->getWindowName(), &wc));
  }
}