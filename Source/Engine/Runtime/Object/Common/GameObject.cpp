module Engine.Runtime.GameObject;


object::CGameObject::CGameObject(EntityId id)
  : CEntity{id}
{
}

void object::CGameObject::attachTransformComponent(CTransformComp transComp)
{
  m_transformComp = std::move(transComp);
}