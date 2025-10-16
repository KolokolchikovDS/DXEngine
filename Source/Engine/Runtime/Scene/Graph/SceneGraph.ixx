export module Engine.Runtime.Scene.Graph;
import :Registry;
import Engine.Runtime.Scene.Node;

import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CSceneGraph
  {
  public:
 
    
    CSceneGraph();

    void update() noexcept;
    
    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode>, NodeId idParent);
    FUniquePtr<CSceneNode> detachNode(NodeId);


    void destroySceneGraph();
    
  private:
    void createRoot();
    void attachNodeToNodeImpl(FUniquePtr<CSceneNode>, CSceneNode*);
    bool validateAttachingNode(const CSceneNode*, NodeId) const;
    bool validateDetachingNode(const CSceneNode*) const;

    FUniquePtr<CSceneRegistry> m_registry;
    FUniquePtr<CSceneNode> m_root;
    
  };
}