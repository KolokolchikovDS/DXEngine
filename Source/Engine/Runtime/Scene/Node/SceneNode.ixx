export module Engine.Runtime.Scene.Node;
export import :Leaf;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import <cassert>;
import <ranges>;
import <functional>;


namespace scene
{
  export class CSceneNode
  {
  public:
    CSceneNode(NodeId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot = false);

    ~CSceneNode()                                = default;
    CSceneNode(const CSceneNode&)                = delete;
    CSceneNode& operator=(const CSceneNode&)     = delete;
    CSceneNode(CSceneNode&&) noexcept            = delete;
    CSceneNode& operator=(CSceneNode&&) noexcept = delete;

    void update() noexcept;


    bool attachChild(FUniquePtr<CSceneNode>);
    [[nodiscard]] FUniquePtr<CSceneNode> detachChild(NodeId);
    void destroyChild(NodeId);

    const CSceneLeaf* content() const noexcept;
    ESceneContentFlag contentFlag() const noexcept { return m_contentFlag; }

    NodeId id() const noexcept { return m_id; }

    const CSceneNode* parent() const noexcept { return m_parent; }
    bool haveChildren() const noexcept;
    size_t childrenCount() const noexcept;
    const CSceneNode* getChild(NodeId) const;
    CSceneNode* getChild(NodeId);
    FVector<CSceneNode*> getChildren();

    const FString& name() const noexcept { return m_name; }

    bool isDirty() const noexcept { return m_transformIsDirty; }
    bool isRootNode() const noexcept { return m_isRootNode; }

    void setLocalTransform(const Transform&) noexcept;
    void setLocalTranslation(const Vec3&) noexcept;
    void setLocalRotation(const Quat&) noexcept;
    void setLocalScale(const Vec3&) noexcept;
    void addLocalTranslation(const Vec3&) noexcept;
    void addLocalRotation(const Quat&) noexcept;
    void addLocalScale(const Vec3&) noexcept;

    const Transform& getLocalTransform() const noexcept { return m_localTransform; }
    Vec3 getLocalTranslation() const noexcept { return m_localTransform.getTranslation(); }
    Quat getLocalRotation() const noexcept { return m_localTransform.getRotation(); }
    Vec3 getLocalScale() const noexcept { return m_localTransform.getScale(); }
    void resetLocalTransform() noexcept;
    void resetLocalTranslation() noexcept;
    void resetLocalRotation() noexcept;
    void resetLocalScale() noexcept;

    void setWorldTransform(const Transform&);
    void setWorldTranslation(const Vec3&);
    void setWorldRotation(const Quat&);
    void setWorldScale(const Vec3&);
    void addWorldTranslation(const Vec3& deltaTrans) { setWorldTranslation(m_worldTransform.getTranslation() + deltaTrans); }
    void addWorldRotation(const Quat& deltaRot) { setWorldRotation(m_worldTransform.getRotation() * deltaRot); }
    void addWorldScale(const Vec3& deltaScale) { setWorldScale(m_worldTransform.getScale() + deltaScale); }

    const Transform& getWorldTransform() const noexcept { return m_worldTransform; }
    Vec3 getWorldTranslation() const noexcept { return m_worldTransform.getTranslation(); }
    Quat getWorldRotation() const noexcept { return m_worldTransform.getRotation(); }
    Vec3 getWorldScale() const noexcept { return m_worldTransform.getScale(); }
    const Matrix& getWorldMatrix() const noexcept { return m_worldTransformMatrix; }

    Vec3 forwardVector() const noexcept { return m_worldTransform.forwardVector(); }
    Vec3 backwardVector() const noexcept { return m_worldTransform.backwardVector(); }
    Vec3 rightVector() const noexcept { return m_worldTransform.rightVector(); }
    Vec3 leftVector() const noexcept { return m_worldTransform.leftVector(); }
    Vec3 upVector() const noexcept { return m_worldTransform.upVector(); }
    Vec3 downVector() const noexcept { return m_worldTransform.downVector(); }

    Vec3 localForwardVector() const noexcept { return m_localTransform.forwardVector(); }
    Vec3 localBackwardVector() const noexcept { return m_localTransform.backwardVector(); }
    Vec3 localRightVector() const noexcept { return m_localTransform.rightVector(); }
    Vec3 localLeftVector() const noexcept { return m_localTransform.leftVector(); }
    Vec3 localUpVector() const noexcept { return m_localTransform.upVector(); }
    Vec3 localDownVector() const noexcept { return m_localTransform.downVector(); }

    void setAndPropagateDirtyTransform() noexcept;

  private:
    void propagateDirtyTransform() noexcept;
    void ensureWorldTransformUpToDate() noexcept;
    void updateWorldTransform() noexcept;
    void setParent(const CSceneNode* parent) noexcept { m_parent = parent; }

    void attachContent(FUniquePtr<CSceneLeaf>);
    [[nodiscard]] FUniquePtr<CSceneLeaf> detachContent();

    
    Transform m_worldTransform{};
    Transform m_localTransform{};
    Matrix m_worldTransformMatrix{};
    bool m_transformIsDirty         = true;
    bool m_isRootNode               = false;
    ESceneContentFlag m_contentFlag = ESceneContentFlag::None;
    NodeId m_id                     = 0;

    FString m_name;
    const CSceneNode* m_parent    = nullptr;
    FUniquePtr<CSceneLeaf> m_leaf = nullptr;
    FHashFlatMap<NodeId, FUniquePtr<CSceneNode>> m_children;
  };
}