#include <gtest/gtest.h>
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.Scene.Node;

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
    auto id      = 10u;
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
    auto childId  = 101u;
    auto parent   = makeUniquePtr<CSceneNode>(parentId, "parent", true);
    auto child    = makeUniquePtr<CSceneNode>(childId, "child");
    parent->update();

    // when
    parent->attachChild(std::move(child));
    auto childPtr = parent->child(childId);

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
    ASSERT_EQ(parent->child(childId), nullptr);
    ASSERT_EQ(parent->childrenCount(), 0u);
  }

  TEST_F(FSceneNodeTest, destroyChildRemovesFromParent)
  {
    // given
    auto parentId = 200u;
    auto childId  = 201u;
    auto parent   = makeUniquePtr<CSceneNode>(parentId, "parent", true);
    auto child    = makeUniquePtr<CSceneNode>(childId, "child");
    parent->attachChild(std::move(child));

    // when
    parent->destroyChild(childId);

    // then
    ASSERT_EQ(parent->child(childId), nullptr);
    ASSERT_EQ(parent->childrenCount(), 0u);
  }

  TEST_F(FSceneNodeTest, localTransformAffectsWorldAfterUpdate)
  {
    // given
    auto id   = 300u;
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
    auto child  = makeUniquePtr<CSceneNode>(401u, "child");
    Vec3 parentT{10.0f, 0.0f, 0.0f};
    Vec3 childLocalT{0.0f, 5.0f, 0.0f};
    auto result = Vec3{10.0f, 5.0f, 0.0f};
    parent->setLocalTranslation(parentT);
    child->setLocalTranslation(childLocalT);
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->child(401u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldTranslation(), result);
  }

  TEST_F(FSceneNodeTest, setWorldOnRootSetsLocalAndWorld)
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

  TEST_F(FSceneNodeTest, setWorldOnChildRecomputesLocalFromParent)
  {
    // given
    auto res1   = Vec3{20.0f, 0.0f, 0.0f};
    auto res2   = Vec3{10.0f, 0.0f, 0.0f};
    auto parent = makeUniquePtr<CSceneNode>(600u, "parent", true);
    auto child  = makeUniquePtr<CSceneNode>(601u, "child");
    parent->setLocalTranslation(Vec3{10.0f, 0.0f, 0.0f});
    parent->attachChild(std::move(child));
    parent->update();

    // when
    auto* childPtr = parent->child(601u);
    ASSERT_NE(childPtr, nullptr);
    childPtr->setWorldTranslation(Vec3{20.0f, 0.0f, 0.0f});
    parent->update();

    // then
    ASSERT_TRUE(childPtr->getWorldTranslation() == res1);
    ASSERT_TRUE(childPtr->getLocalTranslation() == res2);
  }

  TEST_F(FSceneNodeTest, propagateDirtyMarksSubtreeButNotParent)
  {
    // given
    auto root     = makeUniquePtr<CSceneNode>(700u, "root", true);
    auto child    = makeUniquePtr<CSceneNode>(701u, "child");
    auto grand    = makeUniquePtr<CSceneNode>(702u, "grand");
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

  TEST_F(FSceneNodeTest, mathParentScaleAffectsChildTranslation)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1000u, "parent", true);
    auto child  = makeUniquePtr<CSceneNode>(1001u, "child");
    parent->setLocalScale(Vec3{2.0f, 2.0f, 2.0f});
    child->setLocalTranslation(Vec3{1.0f, 2.0f, 3.0f});
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->child(1001u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldTranslation(), Vec3(2.0f, 4.0f, 6.0f));
  }

  TEST_F(FSceneNodeTest, mathWorldScaleComposesParentTimesChild)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1010u, "parent", true);
    auto child  = makeUniquePtr<CSceneNode>(1011u, "child");
    parent->setLocalScale(Vec3{2.0f, 3.0f, 4.0f});
    child->setLocalScale(Vec3{0.5f, 2.0f, 1.0f});
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->child(1011u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldScale(), Vec3(1.0f, 6.0f, 4.0f));
  }

  TEST_F(FSceneNodeTest, mathRotation180OnParentAffectsChildTranslation)
  {
    // given
    auto parent    = makeUniquePtr<CSceneNode>(1020u, "parent", true);
    auto child     = makeUniquePtr<CSceneNode>(1021u, "child");
    const float pi = 3.14159265358979323846f;
    parent->setLocalRotation(createQuatFromAxisAngleRadians(Vec3{0.0f, 1.0f, 0.0f}, pi));
    parent->setLocalTranslation(Vec3{10.0f, 0.0f, 0.0f});
    child->setLocalTranslation(Vec3{0.0f, 0.0f, 5.0f});
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->child(1021u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldTranslation(), Vec3(10.0f, 0.0f, -5.0f));
  }

  TEST_F(FSceneNodeTest, mathDirectionVectorsFromWorldRotationOnRoot180Y)
  {
    // given
    auto root = makeUniquePtr<CSceneNode>(1030u, "root", true);
    root->update();
    const float pi = 3.14159265358979323846f;

    // when
    root->setWorldRotation(createQuatFromAxisAngleRadians(Vec3{0.0f, 1.0f, 0.0f}, pi));
    root->update();

    // then
    ASSERT_TRUE(root->forwardVector().isNearEqual( Vec3(0.0f, 0.0f, -1.0f)));
    ASSERT_TRUE(root->rightVector().isNearEqual( Vec3(-1.0f, 0.0f, 0.0f)));
    ASSERT_TRUE(root->upVector().isNearEqual( Vec3(0.0f, 1.0f, 0.0f)));
  }

  TEST_F(FSceneNodeTest, mathSetWorldRotationOnChildKeepsWorldOrientationWithRotatedParent)
  {
    // given
    auto parent    = makeUniquePtr<CSceneNode>(1040u, "parent", true);
    auto child     = makeUniquePtr<CSceneNode>(1041u, "child");
    const float pi = 3.14159265358979323846f;
    parent->setLocalRotation(createQuatFromAxisAngleRadians(Vec3{0.0f, 1.0f, 0.0f}, pi));
    parent->attachChild(std::move(child));
    parent->update();

    // when
    auto* childPtr = parent->child(1041u);
    ASSERT_NE(childPtr, nullptr);
    childPtr->setWorldRotation(createQuatFromAxisAngleRadians(Vec3{1.0f, 0.0f, 0.0f}, pi));
    parent->update();

    // then
    ASSERT_TRUE(childPtr->forwardVector().isNearEqual(Vec3(0.0f, 0.0f, -1.0f)));
    ASSERT_TRUE(childPtr->upVector().isNearEqual(Vec3(0.0f, -1.0f, 0.0f)));
    ASSERT_TRUE(childPtr->rightVector().isNearEqual(Vec3(1.0f, 0.0f, 0.0f)));
  }

  TEST_F(FSceneNodeTest, mathTrsCompositionParentSRTChildTranslationAlongLocalForward)
  {
    // given
    auto parent    = makeUniquePtr<CSceneNode>(1050u, "parent", true);
    auto child     = makeUniquePtr<CSceneNode>(1051u, "child");
    const float pi = 3.14159265358979323846f;
    parent->setLocalScale(Vec3{2.0f, 1.0f, 1.0f});
    parent->setLocalRotation(createQuatFromAxisAngleRadians(Vec3{0.0f, 1.0f, 0.0f}, pi)); // 180 deg around Y
    parent->setLocalTranslation(Vec3{10.0f, 0.0f, 0.0f});
    child->setLocalTranslation(Vec3{0.0f, 0.0f, 5.0f});
    parent->attachChild(std::move(child));

    // when
    parent->update();

    // then
    const auto* childPtr = parent->child(1051u);
    ASSERT_NE(childPtr, nullptr);
    ASSERT_EQ(childPtr->getWorldTranslation(), Vec3(10.0f, 0.0f, -5.0f));
  }

  TEST_F(FSceneNodeTest, getSubtreeIds)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1050u, "parent", true);
    auto child1 = makeUniquePtr<CSceneNode>(1051u, "child1");
    auto child2 = makeUniquePtr<CSceneNode>(1052u, "child2");
    auto child3 = makeUniquePtr<CSceneNode>(1053u, "child3");
    auto child4 = makeUniquePtr<CSceneNode>(1054u, "child4");
    auto child5 = makeUniquePtr<CSceneNode>(1055u, "child5");

    // when
    parent->attachChild(std::move(child1));
    parent->attachChild(std::move(child2));
    parent->attachChild(std::move(child3));
    parent->attachChild(std::move(child4));
    parent->attachChild(std::move(child5));

    // then
    auto subtreeIds = parent->subtreeIds();
    ASSERT_EQ(subtreeIds.size(), 6);
    ASSERT_EQ(subtreeIds.size(), parent->subtreeCount());
    const FSet<uint32> set{subtreeIds.begin(), subtreeIds.end()};
    ASSERT_TRUE(set.contains(1050u));
    ASSERT_TRUE(set.contains(1051u));
    ASSERT_TRUE(set.contains(1052u));
    ASSERT_TRUE(set.contains(1053u));
    ASSERT_TRUE(set.contains(1054u));
    ASSERT_TRUE(set.contains(1055u));
  }

  TEST_F(FSceneNodeTest, getSubtreeIds2)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1050u, "parent", true);
    auto child1 = makeUniquePtr<CSceneNode>(1051u, "child1");
    auto child2 = makeUniquePtr<CSceneNode>(1052u, "child2");
    auto child3 = makeUniquePtr<CSceneNode>(1053u, "child3");
    auto child4 = makeUniquePtr<CSceneNode>(1054u, "child4");
    auto child5 = makeUniquePtr<CSceneNode>(1055u, "child5");

    // when
    child1->attachChild(std::move(child2));
    child1->attachChild(std::move(child3));
    child1->attachChild(std::move(child4));
    child1->attachChild(std::move(child5));
    parent->attachChild(std::move(child1));

    // then
    auto subtreeIds = parent->subtreeIds();
    ASSERT_EQ(subtreeIds.size(), 6);
    ASSERT_EQ(subtreeIds.size(), parent->subtreeCount());
    const FSet<uint32> set{subtreeIds.begin(), subtreeIds.end()};
    ASSERT_TRUE(set.contains(1050u));
    ASSERT_TRUE(set.contains(1051u));
    ASSERT_TRUE(set.contains(1052u));
    ASSERT_TRUE(set.contains(1053u));
    ASSERT_TRUE(set.contains(1054u));
    ASSERT_TRUE(set.contains(1055u));
  }

  TEST_F(FSceneNodeTest, getSubtreeIds3)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1050u, "parent", true);
    auto child1 = makeUniquePtr<CSceneNode>(1051u, "child1");
    auto child2 = makeUniquePtr<CSceneNode>(1052u, "child2");
    auto child3 = makeUniquePtr<CSceneNode>(1053u, "child3");
    auto child4 = makeUniquePtr<CSceneNode>(1054u, "child4");
    auto child5 = makeUniquePtr<CSceneNode>(1055u, "child5");

    // when
    child4->attachChild(std::move(child5));
    child3->attachChild(std::move(child4));
    child2->attachChild(std::move(child3));
    child1->attachChild(std::move(child2));
    
    parent->attachChild(std::move(child1));

    // then
    auto subtreeIds = parent->subtreeIds();
    ASSERT_EQ(subtreeIds.size(), 6);
    ASSERT_EQ(subtreeIds.size(), parent->subtreeCount());
    const FSet<uint32> set{subtreeIds.begin(), subtreeIds.end()};
    ASSERT_TRUE(set.contains(1050u));
    ASSERT_TRUE(set.contains(1051u));
    ASSERT_TRUE(set.contains(1052u));
    ASSERT_TRUE(set.contains(1053u));
    ASSERT_TRUE(set.contains(1054u));
    ASSERT_TRUE(set.contains(1055u));
  }

  TEST_F(FSceneNodeTest, getSubtreeIds4)
  {
    // given
    auto parent = makeUniquePtr<CSceneNode>(1050u, "parent", true);
    auto child1 = makeUniquePtr<CSceneNode>(1051u, "child1");
    auto child2 = makeUniquePtr<CSceneNode>(1052u, "child2");
    auto child3 = makeUniquePtr<CSceneNode>(1053u, "child3");
    auto child4 = makeUniquePtr<CSceneNode>(1054u, "child4");
    auto child5 = makeUniquePtr<CSceneNode>(1055u, "child5");
    auto child6 = makeUniquePtr<CSceneNode>(1056u, "child6");
    auto child7 = makeUniquePtr<CSceneNode>(1057u, "child7");
    auto child8 = makeUniquePtr<CSceneNode>(1058u, "child8");
    auto child9 = makeUniquePtr<CSceneNode>(1059u, "child9");
    auto child10 = makeUniquePtr<CSceneNode>(1060u, "child10");

    // when
    child7->attachChild(std::move(child8));
    child7->attachChild(std::move(child9));
    child7->attachChild(std::move(child10));

    child3->attachChild(std::move(child7));
    child3->attachChild(std::move(child6));
    child3->attachChild(std::move(child5));
    child3->attachChild(std::move(child4));
    child2->attachChild(std::move(child3));
    child1->attachChild(std::move(child2));
    parent->attachChild(std::move(child1));

    // then
    auto subtreeIds = parent->subtreeIds();
    ASSERT_EQ(subtreeIds.size(), 11);
    ASSERT_EQ(subtreeIds.size(), parent->subtreeCount());
    const FSet<uint32> set{subtreeIds.begin(), subtreeIds.end()};
    ASSERT_TRUE(set.contains(1050u));
    ASSERT_TRUE(set.contains(1051u));
    ASSERT_TRUE(set.contains(1052u));
    ASSERT_TRUE(set.contains(1053u));
    ASSERT_TRUE(set.contains(1054u));
    ASSERT_TRUE(set.contains(1055u));
    ASSERT_TRUE(set.contains(1056u));
    ASSERT_TRUE(set.contains(1057u));
    ASSERT_TRUE(set.contains(1058u));
    ASSERT_TRUE(set.contains(1059u));
    ASSERT_TRUE(set.contains(1060u));
  }
}