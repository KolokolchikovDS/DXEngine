#include <gtest/gtest.h>
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.SceneGraph;

namespace sceneNodeTest
{
  using namespace scene;

  struct FSceneNodeTest : testing::Test
  {
  };

  TEST_F(FSceneNodeTest, defaultNode)
  {
    // given
    auto id      = 1;
    FString name = "node";

    //when
    auto node = makeUniquePtr<CSceneNode>(id, name);

    //then
    ASSERT_EQ(node->name(), name);
    ASSERT_EQ(node->id(), id);
    ASSERT_EQ(node->isRootNode(), false);
    ASSERT_EQ(node->parent(), nullptr);
    ASSERT_EQ(node->isDirty(), true);
  }

  TEST_F(FSceneNodeTest, rootNodeFlag)
  {
    // given
    auto id = 10u;
    FString name = "root";

    // when
    auto root = makeUniquePtr<CSceneNode>(id, name, true);

    // then
    ASSERT_TRUE(root->isRootNode());
    ASSERT_EQ(root->parent(), nullptr);
  }

  TEST_F(FSceneNodeTest, attachAndDetachChild)
  {
    // given
    auto parentId = 100u;
    auto childId = 101u;
    auto parent = makeUniquePtr<CSceneNode>(parentId, "parent", true);
    auto child = makeUniquePtr<CSceneNode>(childId, "child");
    parent->update();

    // when
    parent->attachChild(std::move(child));
    auto childPtr = parent->getChild(childId);

    // then
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->parent(), parent.get());
    ASSERT_TRUE(childPtr->isDirty());

    // when
    parent->update();

    // then
    ASSERT_FALSE(parent->isDirty());
    ASSERT_FALSE(childPtr->isDirty());

    // when
    auto detached = parent->detachChild(childId);

    // then
    ASSERT_NE(detached, nullptr);
    ASSERT_EQ(detached->parent(), nullptr);
    ASSERT_EQ(parent->getChild(childId), nullptr);
    ASSERT_EQ(parent->childCount(), 0u);
  }

  TEST_F(FSceneNodeTest, destroyChildRemovesFromParent)
  {
    // given
    auto parentId = 200u;
    auto childId = 201u;
    auto parent = makeUniquePtr<CSceneNode>(parentId, "parent", true);
    auto child = makeUniquePtr<CSceneNode>(childId, "child");
    parent->attachChild(std::move(child));

    // when
    parent->destroyChild(childId);

    // then
    ASSERT_EQ(parent->getChild(childId), nullptr);
    ASSERT_EQ(parent->childCount(), 0u);
  }

   TEST_F(FSceneNodeTest, localTransformAffectsWorldAfterUpdate)
  {
    // given
    auto id = 300u;
    auto node = makeUniquePtr<CSceneNode>(id, "node", true);
    Vec3 expectedTranslation{1.0f, 2.0f, 3.0f};

    // when
    node->setLocalTranslation(expectedTranslation);
    node->update();

    // then
    ASSERT_TRUE(node->getWorldTranslation() == expectedTranslation);
    ASSERT_FALSE(node->isDirty());
  }

  TEST_F(FSceneNodeTest, hierarchyWorldCompositionWithTranslations)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(400u, "parent", true);
    auto child = makeUniquePtr<CSceneNode>(401u, "child");
    Vec3 parentT{10.0f, 0.0f, 0.0f};
    Vec3 childLocalT{0.0f, 5.0f, 0.0f};
    auto result = Vec3{10.0f, 5.0f, 0.0f};
    parent->setLocalTranslation(parentT);
    child->setLocalTranslation(childLocalT);
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->getChild(401u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldTranslation(), result);
  }

  TEST(CSceneNodeTest, setWorldOnRootSetsLocalAndWorld)
  {
    // given
    auto root = makeUniquePtr<CSceneNode>(500u, "root", true);
    root->update();
    Vec3 worldT{3.0f, 4.0f, 5.0f};

    // when
    root->setWorldTranslation(worldT);
    root->update();

    // then
    ASSERT_TRUE(root->getWorldTranslation() == worldT);
    ASSERT_TRUE(root->getLocalTranslation() == worldT);
  }

  TEST(CSceneNodeTest, setWorldOnChildRecomputesLocalFromParent)
  {
    // given
    auto res1 = Vec3{20.0f, 0.0f, 0.0f};
    auto res2 = Vec3{10.0f, 0.0f, 0.0f};
    auto parent = makeUniquePtr<CSceneNode>(600u, "parent", true);
    auto child = makeUniquePtr<CSceneNode>(601u, "child");
    parent->setLocalTranslation(Vec3{10.0f, 0.0f, 0.0f});
    parent->attachChild(std::move(child));
    parent->update();

    // when
    auto* childPtr = parent->getChild(601u);
    ASSERT_NE(childPtr, nullptr);
    childPtr->setWorldTranslation(Vec3{20.0f, 0.0f, 0.0f});
    parent->update();

    // then
    ASSERT_TRUE(childPtr->getWorldTranslation() == res1);
    ASSERT_TRUE(childPtr->getLocalTranslation() == res2);
  }

  TEST(CSceneNodeTest, propagateDirtyMarksSubtreeButNotParent)
  {
    // given
    auto root = makeUniquePtr<CSceneNode>(700u, "root", true);
    auto child = makeUniquePtr<CSceneNode>(701u, "child");
    auto grand = makeUniquePtr<CSceneNode>(702u, "grand");
    auto childRaw = child.get();
    auto grandRaw = grand.get();
    child->attachChild(std::move(grand));
    root->attachChild(std::move(child));
    root->update();

    // when
    childRaw->setLocalTranslation(Vec3{1.0f, 0.0f, 0.0f});

    // then
    ASSERT_FALSE(root->isDirty());
    ASSERT_TRUE(childRaw->isDirty());
    ASSERT_TRUE(grandRaw->isDirty());
  }
  
}