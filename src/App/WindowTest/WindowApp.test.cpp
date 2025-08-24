#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <Windows.h>

import WindowApp;



namespace windowAppTest
{
  TEST(windowTest, defaultTitle)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

      //when
    std::string str1("DxEngine");
    std::string str2(pWindow->getTitle());

    // then
    EXPECT_EQ(str1, str2);
  }

  TEST(windowTest, setTitle)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // when
    pWindow->setTitle("New Title");

    // then
    EXPECT_EQ("New Title", pWindow->getTitle());
  }

  TEST(windowTest, windowDimensions)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // then
    EXPECT_EQ(800, pWindow->windowWidth());
    EXPECT_EQ(600, pWindow->windowHeight());
  }

  TEST(windowTest, processMessagesNoMessages)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // when
    auto result = wnd::Window::processMessages();

    // then
    EXPECT_FALSE(result.has_value()); // No messages to process
  }

  TEST(windowTest, getWindowHandle)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // when
    HWND hwnd = pWindow->getHwnd();

    // then
    EXPECT_NE(nullptr, hwnd); // Ensure the handle is valid
  }

  TEST(windowTest, windowClassInstance)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // when
    HINSTANCE instance    = pWindow->getWindowInstance();
    const CHAR* className = pWindow->getWindowName();

    // then
    EXPECT_NE(nullptr, instance);        // Ensure the instance is valid
    EXPECT_STREQ("DxEngine", className); // Ensure the class name matches
  }

  TEST(windowTest, windowCreation)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // Ensure the pWindow is created successfully
    HWND hwnd = pWindow->getHwnd();
    EXPECT_NE(nullptr, hwnd);

    // Check if the pWindow class is registered
    WNDCLASS wc;
    EXPECT_TRUE(GetClassInfo(pWindow->getWindowInstance(), pWindow->getWindowName(), &wc));
  }

  TEST(windowTest, keyboardAndMouseInitialization)
  {
    std::unique_ptr<wnd::Window> pWindow = std::make_unique<wnd::Window>(800, 600);

    // Ensure keyboard and mouse are initialized
    EXPECT_NE(nullptr, pWindow->keyboard());
    EXPECT_NE(nullptr, pWindow->mouse());
  }
}