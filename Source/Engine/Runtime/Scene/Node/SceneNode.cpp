module Engine.Runtime.SceneNode;
import Engine.Runtime.SceneNodeChildManager;
import Engine.Foundation.CoreTypes;

scene::CSceneNode::CSceneNode(NodeId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot)
    : m_isRootNode(isRoot),
      m_id(id),
      m_name(name)
{
  if (content)
    attachContent(std::move(content));
  else
    logError("CSceneNode::attachContent - Try attach nullptr content to Node Id: ", m_id);
  
}