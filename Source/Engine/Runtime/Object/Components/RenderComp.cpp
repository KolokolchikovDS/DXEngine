module Engine.Runtime.GameObject.RenderComp;


object::CRenderComp::CRenderComp(asset::CMeshHandle mesh, EntityId id)
  : m_mesh(std::move(mesh)),
    m_ownerId(id)
{
}