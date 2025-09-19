#include <Windows.h>
#include <gtest/gtest.h>

import Engine.Platform.Window.WindowApp;
import Engine.Foundation.CoreTypes;
import <memory>;
import <string>;


namespace windowAppTest
{
  struct FWindowTest : public testing::Test
  {
    void SetUp() override {}
    void TearDown() override {}
  };
  
  TEST_F(FWindowTest, setTitle)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    pWindow->setTitle(WString(L"New Title"));
    EXPECT_EQ(WString(L"New Title"), pWindow->getTitle());
  }

  TEST_F(FWindowTest, processMessagesNoMessages)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    auto result = wnd::CWindow::processMessages();
    EXPECT_FALSE(result.has_value());
  }

  TEST_F(FWindowTest, getWindowHandle)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    HWND hwnd = pWindow->getHwnd();
    EXPECT_NE(nullptr, hwnd);
    EXPECT_NE(FALSE, ::IsWindow(hwnd));
  }

  TEST_F(FWindowTest, windowNameAndInstance)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    EXPECT_NE(nullptr, pWindow->getWindowInstance());
    EXPECT_STREQ(L"DxEngine", pWindow->getWindowName());
  }

  TEST_F(FWindowTest, keyboardAndMouseAccessors)
  {
    auto pWindow  = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    const auto& k = pWindow->keyboard();
    const auto& m = pWindow->mouse();
    (void)k;
    (void)m;
    SUCCEED();
  }

  TEST_F(FWindowTest, processMessagesAfterTitleChange)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    pWindow->setTitle(WString(L"Another Title"));
    auto result = wnd::CWindow::processMessages();
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(WString(L"Another Title"), pWindow->getTitle());
  }

  TEST_F(FWindowTest, processMessagesQuit)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    ::PostMessageW(pWindow->getHwnd(), WM_CLOSE, 0, 0);
    auto result = wnd::CWindow::processMessages();
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(0, result.value());
  }
  
  TEST_F(FWindowTest, setTitleTwice)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    pWindow->setTitle(WString(L"Title A"));
    EXPECT_EQ(WString(L"Title A"), pWindow->getTitle());
    pWindow->setTitle(WString(L"Title B"));
    EXPECT_EQ(WString(L"Title B"), pWindow->getTitle());
  }

  TEST_F(FWindowTest, getTitleAfterProcessMessages)
  {
    auto pWindow    = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    WString initial = pWindow->getTitle();
    (void)wnd::CWindow::processMessages();
    EXPECT_EQ(initial, pWindow->getTitle());
  }

  TEST_F(FWindowTest, handleIsStable)
  {
    auto pWindow = std::make_unique<wnd::CWindow>(wnd::SWindowParams{});
    HWND hwnd1 = pWindow->getHwnd();
    (void)wnd::CWindow::processMessages();
    HWND hwnd2 = pWindow->getHwnd();
    EXPECT_EQ(hwnd1, hwnd2);
  }
}