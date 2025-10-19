export module Engine.Runtime.Scene.Node;
export import :Leaf;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import <cassert>;
import <string>;
import <optional>;

namespace scene
{
  export class CSceneNode;
  export using NodeChildrenFlatMap = FHashFlatMap<NodeId, FUniquePtr<CSceneNode>>;
  
  class CSceneNode
  {
  public:
    CSceneNode(NodeId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot = false);
    CSceneNode(NodeId id, const FString& name, bool isRoot = false);
    
    ~CSceneNode()                                = default;
    CSceneNode(const CSceneNode&)                = delete;
    CSceneNode& operator=(const CSceneNode&)     = delete;
    CSceneNode(CSceneNode&&) noexcept            = delete;
    CSceneNode& operator=(CSceneNode&&) noexcept = delete;

    void update() noexcept;

    void attachChild(FUniquePtr<CSceneNode>);
    [[nodiscard]] FUniquePtr<CSceneNode> detachChild(NodeId);
    void destroyChild(NodeId);

    const CSceneLeaf* content() const noexcept;
    ESceneContentFlag contentFlag() const noexcept;

    NodeId id() const noexcept;
    std::string_view name() const noexcept;

    const CSceneNode* parent() const noexcept;

    bool haveChildren() const noexcept;
    size_t childrenCount() const noexcept;
    const CSceneNode* child(NodeId) const;
    CSceneNode* child(NodeId);

    const NodeChildrenFlatMap& children() const noexcept;
    NodeChildrenFlatMap& children() noexcept;
    FVector<CSceneNode*> childrenRaw();
    FVector<const CSceneNode*> childrenRaw() const;
    auto childrenView() const;
    
    bool canAttachChild(NodeId) const;
    bool canDetachChild(NodeId) const;
    
    FVector<NodeId> subtreeIds() const;
    size_t subtreeCount() const noexcept;

    bool isDirty() const noexcept;
    bool isRootNode() const noexcept;

    void setLocalTransform(const Transform&) noexcept;
    void setLocalTranslation(const Vec3&) noexcept;
    void setLocalRotation(const Quat&) noexcept;
    void setLocalScale(const Vec3&) noexcept;
    void addLocalTranslation(const Vec3&) noexcept;
    void addLocalRotation(const Quat&) noexcept;
    void addLocalScale(const Vec3&) noexcept;

    const Transform& getLocalTransform() const noexcept;
    Vec3 getLocalTranslation() const noexcept;
    Quat getLocalRotation() const noexcept;
    Vec3 getLocalScale() const noexcept;
    void resetLocalTransform() noexcept;
    void resetLocalTranslation() noexcept;
    void resetLocalRotation() noexcept;
    void resetLocalScale() noexcept;

    void setWorldTransform(const Transform&);
    void setWorldTranslation(const Vec3&);
    void setWorldRotation(const Quat&);
    void setWorldScale(const Vec3&);
    void addWorldTranslation(const Vec3&);
    void addWorldRotation(const Quat&);
    void addWorldScale(const Vec3&);

    const Transform& getWorldTransform() const noexcept;
    Vec3 getWorldTranslation() const noexcept;
    Quat getWorldRotation() const noexcept;
    Vec3 getWorldScale() const noexcept;
    const Matrix& getWorldMatrix() const noexcept;

    Vec3 forwardVector() const noexcept;
    Vec3 backwardVector() const noexcept;
    Vec3 rightVector() const noexcept;
    Vec3 leftVector() const noexcept;
    Vec3 upVector() const noexcept;
    Vec3 downVector() const noexcept;

    Vec3 localForwardVector() const noexcept;
    Vec3 localBackwardVector() const noexcept;
    Vec3 localRightVector() const noexcept;
    Vec3 localLeftVector() const noexcept;
    Vec3 localUpVector() const noexcept;
    Vec3 localDownVector() const noexcept;

    void setAndPropagateDirtyTransform() noexcept;

  private:
    void propagateDirtyTransform() noexcept;
    void ensureWorldTransformUpToDate() noexcept;
    void updateWorldTransform() noexcept;
    void setParent(const CSceneNode* parent) noexcept;

    void attachContent(FUniquePtr<CSceneLeaf>);

    void collectSubtreeIds(FVector<NodeId>& out) const;
    void collectSubtreeCount(size_t& out) const noexcept;

    Transform m_worldTransform{};
    Transform m_localTransform{};
    Matrix m_worldTransformMatrix{};
    bool m_transformIsDirty         = true;
    bool m_isRootNode               = false;
    ESceneContentFlag m_contentFlag = ESceneContentFlag::None;

    NodeId m_id    = 0;
    FString m_name = "UndefinedName";

    const CSceneNode* m_parent    = nullptr;
    FUniquePtr<CSceneLeaf> m_leaf = nullptr;
    NodeChildrenFlatMap m_children;
  };
}