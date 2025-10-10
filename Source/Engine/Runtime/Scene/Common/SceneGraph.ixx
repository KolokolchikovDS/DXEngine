export module Engine.Runtime.SceneGraph;
export import :Node;
export import :Leaf;

import Engine.Foundation.CoreTypes;
#include <vector>

namespace scene
{
  class CSceneGraph
  {
  public:
    using SceneNodeContainer = FHashFlatMap<NodeId, CSceneNode*>;
    
    CSceneGraph()
    {
    }


    bool attachRoot(FUniquePtr<CSceneNode>);

    bool attachNodeToRoote(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode> node, NodeId idDest);


  private:
    bool registerNode(CSceneNode*);
    bool registerContent(SceneNodeContainer&, CSceneNode*, auto regIt);

    
    FUniquePtr<CSceneNode> m_root;


    SceneNodeContainer m_nodeRegistry;
    
    SceneNodeContainer m_staticMeshes;
    SceneNodeContainer m_dynamicMeshes;
    SceneNodeContainer m_skeletalMeshes;
    SceneNodeContainer m_cameras;
    SceneNodeContainer m_lights;
    SceneNodeContainer m_emptyNodes;
 

  };
}