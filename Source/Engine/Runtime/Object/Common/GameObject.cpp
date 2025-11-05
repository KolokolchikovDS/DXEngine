module Engine.Runtime.GameObject;


object::CGameObject::CGameObject(EntityId id)
  : CEntity{id}
{
}

void object::CGameObject::attachTransformComponent(CTransformComp transComp)
{
  transComp.setOwner(id());
  m_transformComp = std::move(transComp);
}

void object::CGameObject::attachRenderComponent(CRenderComp renderComp)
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
