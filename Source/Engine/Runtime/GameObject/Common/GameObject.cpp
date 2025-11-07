module Engine.Runtime.GameObject;


object::CGameObject::CGameObject(EntityId id)
  : m_id{id}
{
}

void object::CGameObject::attachTransformComponent(CMovementComp transComp)
{
  transComp.setOwner(id());
  m_transformComp = std::move(transComp);
}

void object::CGameObject::attachRenderComponent(CRenderComponent renderComp)
{
  renderComp.setOwner(id());
  m_renderComp = std::move(renderComp);
}

bool object::CGameObject::haveTransformComponent() const noexcept
{
  return m_transformComp.has_value();
}

bool object::CGameObject::haveRenderComponent() const noexcept
{
  return m_renderComp.has_value();
}
