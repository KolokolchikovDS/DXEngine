#include <gtest/gtest.h>
import Engine.Runtime.Scene.Graph;
import Engine.Runtime.Scene.Content;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;


namespace sceneGraphTest
{
  using namespace scene;

  namespace
  {
    FUniquePtr<CSceneNode> createNode(EntityId id, FString name, ESceneContentFlag content = ESceneContentFlag::None)
    {
      switch (content)
      {
      case ESceneContentFlag::None:
        return makeUniquePtr<CSceneNode>(id, name);
      case ESceneContentFlag::Mesh:
        return makeUniquePtr<CSceneNode>(id, name, makeUniquePtr<CMeshInstance>(SMeshInfo{}, "mesh"));
      case ESceneContentFlag::Light:
        return makeUniquePtr<CSceneNode>(id, name, makeUniquePtr<CLight>("light"));
      case ESceneContentFlag::Camera:
        return makeUniquePtr<CSceneNode>(id, name, makeUniquePtr<CPerspectiveCamera>(SPerspectiveCameraInfo{}, "camera"));
      default:
        return makeUniquePtr<CSceneNode>(id, name);
      }
    }
  }

  struct FSceneGraphTest : testing::Test
  {
    FUniquePtr<CSceneGraph> pScene;

    void SetUp() override
    {
      pScene = makeUniquePtr<CSceneGraph>();
    }
  };

  TEST_F(FSceneGraphTest, defaultGraph)
  {
    // then
    ASSERT_TRUE(pScene);
    ASSERT_TRUE(pScene->root());
    ASSERT_TRUE(pScene->allNodes().size() == 1);
  }

  TEST_F(FSceneGraphTest, attachNodeToRoot)
  {
    // given
    auto id    = 1005;
    auto pNode = createNode(id, "node1", ESceneContentFlag::Mesh);

    // when
    auto res = pScene->attachNodeToRoot(std::move(pNode));
    auto allNodes = pScene->allNodes();
    auto meshes   = pScene->meshes();

    // then
    ASSERT_TRUE(res);
    ASSERT_EQ(allNodes.size(), 2);
    ASSERT_EQ(meshes.size(), 1);
    ASSERT_TRUE(meshes.contains(id));
  }

  TEST_F(FSceneGraphTest, attachNodeToNode)
  {
    // given
    auto id1    = 1005;
    auto id2    = 100010;
    auto pNode1 = createNode(id1, "node1", ESceneContentFlag::Mesh);
    auto pNode2 = createNode(id2, "node2", ESceneContentFlag::Light);

    // when
    auto res1 = pScene->attachNodeToRoot(std::move(pNode1));
    auto res2 = pScene->attachNodeToNode(std::move(pNode2), id1);
    auto allNodes = pScene->allNodes();
    auto meshes   = pScene->meshes();
    auto lights = pScene->lights();

    // then
    ASSERT_TRUE(res1);
    ASSERT_TRUE(res2);
    ASSERT_EQ(allNodes.size(), 3);
    ASSERT_EQ(meshes.size(), 1);
    ASSERT_EQ(lights.size(), 1);
    ASSERT_TRUE(meshes.contains(id1));
    ASSERT_TRUE(lights.contains(id2));
    ASSERT_TRUE(meshes.at(id1)->child(id2));
  }

  TEST_F(FSceneGraphTest, attachPrebuiltSubtreeToRoot)
  {
    // given
    const auto rootId = 1010;
    const auto bId = 1011;
    const auto cId = 1012;
    const auto dId = 1013;
    auto pRootChild = createNode(rootId, "A", ESceneContentFlag::Mesh);
    auto pB         = createNode(bId, "B", ESceneContentFlag::Light);
    auto pC         = createNode(cId, "C", ESceneContentFlag::Camera);
    auto pD         = createNode(dId, "D", ESceneContentFlag::None);

    // when
    pB->attachChild(std::move(pD));               
    pRootChild->attachChild(std::move(pB));      
    pRootChild->attachChild(std::move(pC));      
    auto resAttach = pScene->attachNodeToRoot(std::move(pRootChild));
    auto all       = pScene->allNodes();
    auto meshes    = pScene->meshes();
    auto lights    = pScene->lights();
    auto cameras   = pScene->cameras();
    auto empty     = pScene->emptyNodes();

    // then
    ASSERT_TRUE(resAttach);

    ASSERT_EQ(all.size(), 5);
    ASSERT_EQ(meshes.size(), 1);
    ASSERT_EQ(lights.size(), 1);
    ASSERT_EQ(cameras.size(), 1);
    ASSERT_EQ(empty.size(), 2);

    ASSERT_TRUE(all.contains(rootId));
    ASSERT_TRUE(all.contains(bId));
    ASSERT_TRUE(all.contains(cId));
    ASSERT_TRUE(all.contains(dId));

    const auto* A = all.at(rootId);
    ASSERT_TRUE(A->child(bId));
    ASSERT_TRUE(A->child(cId));
    ASSERT_TRUE(all.at(bId)->child(dId));
  }

  TEST_F(FSceneGraphTest, detachLeafNode)
  {
    // given
    auto idParent = 1020;
    auto idLeaf   = 1021;
    auto pParent  = createNode(idParent, "P", ESceneContentFlag::Mesh);
    auto pLeaf    = createNode(idLeaf,   "L", ESceneContentFlag::Light);

    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(pParent)));
    ASSERT_TRUE(pScene->attachNodeToNode(std::move(pLeaf), idParent));
    {
      auto all = pScene->allNodes();
      ASSERT_EQ(all.size(), 3); 
    }

    // when
    auto detachedLeaf = pScene->detachNode(idLeaf);

    // then
    ASSERT_TRUE(detachedLeaf);
    ASSERT_EQ(detachedLeaf->id(), idLeaf);
    ASSERT_EQ(detachedLeaf->parent(), nullptr);      
    ASSERT_FALSE(detachedLeaf->haveChildren());      
    auto all   = pScene->allNodes();
    auto lights = pScene->lights();
    ASSERT_EQ(all.size(), 2);                       
    ASSERT_FALSE(lights.contains(idLeaf));           
    ASSERT_FALSE(all.at(idParent)->child(idLeaf));   
    
    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(detachedLeaf)));
    auto all2    = pScene->allNodes();
    auto lights2 = pScene->lights();
    ASSERT_EQ(all2.size(), 3);
    ASSERT_TRUE(lights2.contains(idLeaf));
  }

  TEST_F(FSceneGraphTest, detachSubtree)
  {
    auto pA = createNode(30, "A", ESceneContentFlag::None);
    auto pB = createNode(31, "B", ESceneContentFlag::Mesh);
    auto pC = createNode(32, "C", ESceneContentFlag::Camera);

    pB->attachChild(std::move(pC)); 
    pA->attachChild(std::move(pB)); 

    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(pA)));
    {
      auto all = pScene->allNodes();
      ASSERT_EQ(all.size(), 4);
    }
    
    auto detachedSubtree = pScene->detachNode(31);
    
    ASSERT_TRUE(detachedSubtree);
    ASSERT_EQ(detachedSubtree->id(), 31);
    ASSERT_TRUE(detachedSubtree->haveChildren());
    ASSERT_TRUE(detachedSubtree->child(32) != nullptr);

    auto all = pScene->allNodes();
    ASSERT_EQ(all.size(), 2);           
    ASSERT_FALSE(all.contains(31));
    ASSERT_FALSE(all.contains(32));
    ASSERT_TRUE(all.contains(30));
    ASSERT_FALSE(all.at(30)->child(31));
    
    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(detachedSubtree)));
    auto all2 = pScene->allNodes();
    ASSERT_EQ(all2.size(), 4);
    ASSERT_TRUE(all2.contains(31));
    ASSERT_TRUE(all2.contains(32));
  }

  TEST_F(FSceneGraphTest, attachDuplicateIdFails)
  {
    auto id = 10100;
    auto n1 = createNode(id, "dupA", ESceneContentFlag::Mesh);
    auto n2 = createNode(id, "dupB", ESceneContentFlag::Light);

    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(n1)));
    {
      auto all = pScene->allNodes();
      ASSERT_EQ(all.size(), 2);
    }

    // when
    auto res = pScene->attachNodeToRoot(std::move(n2));

    // then
    ASSERT_FALSE(res);
    auto all    = pScene->allNodes();
    auto lights = pScene->lights();
    ASSERT_EQ(all.size(), 2);          
    ASSERT_FALSE(lights.contains(id)); 
  }

  TEST_F(FSceneGraphTest, cyclicAttachPrebuiltTreeFails)
  {
    // given
    auto pX = createNode(200, "X", ESceneContentFlag::None);
    auto pY = createNode(201, "Y", ESceneContentFlag::None);
    pX->attachChild(std::move(pY)); 
    
    auto res = pScene->attachNodeToNode(std::move(pX), 201);

    // then
    ASSERT_FALSE(res);
    ASSERT_EQ(pScene->allNodes().size(), 1); 
  }
  
  TEST_F(FSceneGraphTest, detachUnknownNodeFails)
  {
    auto before = pScene->allNodes().size();
    auto out    = pScene->detachNode(999999);
    ASSERT_EQ(out, nullptr);
    ASSERT_EQ(pScene->allNodes().size(), before);
  }

  TEST_F(FSceneGraphTest, detachRootNodeFails)
  {
    ASSERT_TRUE(pScene->root());
    auto rootId = pScene->root()->id();

    auto out = pScene->detachNode(rootId);
    ASSERT_EQ(out, nullptr);
    ASSERT_TRUE(pScene->allNodes().contains(rootId));
    ASSERT_EQ(pScene->allNodes().size(), 1);
  }

  TEST_F(FSceneGraphTest, destroySceneGraphClearsRegistry)
  {
    ASSERT_TRUE(pScene->attachNodeToRoot(createNode(300u, "A", ESceneContentFlag::Mesh)));
    ASSERT_TRUE(pScene->attachNodeToRoot(createNode(301u, "B", ESceneContentFlag::Light)));
    ASSERT_GT(pScene->allNodes().size(), 1);

    // when
    pScene->destroySceneGraph();

    // then
    ASSERT_EQ(pScene->allNodes().size(), 0);
  }

  TEST_F(FSceneGraphTest, detachAndReattachSubtreeKeepsStructure)
  {
    auto pP = createNode(400, "P", ESceneContentFlag::Mesh);
    auto pQ = createNode(401, "Q", ESceneContentFlag::Camera);
    auto pR = createNode(402, "R", ESceneContentFlag::Light);

    pQ->attachChild(std::move(pR)); // Q -> R
    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(pP)));
    ASSERT_TRUE(pScene->attachNodeToNode(std::move(pQ), 400));
    {
      auto all = pScene->allNodes();
      ASSERT_EQ(all.size(), 4);
      ASSERT_TRUE(all.at(400)->child(401));
      ASSERT_TRUE(all.at(401)->child(402));
    }

    // when:
    auto subtree = pScene->detachNode(401u);

    // then: 
    ASSERT_TRUE(subtree);
    ASSERT_TRUE(subtree->child(402u));
    
    auto all = pScene->allNodes();
    ASSERT_EQ(all.size(), 2);
    ASSERT_FALSE(all.contains(401u));
    ASSERT_FALSE(all.contains(402u));

    // when
    ASSERT_TRUE(pScene->attachNodeToRoot(std::move(subtree)));

    // then
    auto all2 = pScene->allNodes();
    ASSERT_EQ(all2.size(), 4);
    ASSERT_TRUE(all2.contains(401));
    ASSERT_TRUE(all2.contains(402));
    ASSERT_TRUE(all2.at(401)->child(402));
  }
}