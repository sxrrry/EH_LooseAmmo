//! Keeps a loose ammunition stack on the ground.
//! The vanilla cartridge models have no collision geometry, so the physics of a
//! dropped stack is never created and the stack would stay in the air exactly
//! where the inventory system put it.
class LooseAmmoStackComponentClass : ScriptComponentClass
{
}

class LooseAmmoStackComponent : ScriptComponent
{
	protected IEntity m_Owner;
	protected bool m_bSnapPending;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		m_Owner = owner;

		if (!Replication.IsServer())
			return;

		// stack spawned outside of an inventory (unpacking with a full inventory)
		m_bSnapPending = true;
		GetGame().GetCallqueue().CallLater(UpdatePlacement, 300, true);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(UpdatePlacement);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdatePlacement()
	{
		if (!m_Owner)
		{
			GetGame().GetCallqueue().Remove(UpdatePlacement);
			return;
		}

		// anything stored in an inventory, a hand or a container is left alone
		if (m_Owner.GetParent())
		{
			m_bSnapPending = true;
			return;
		}

		if (!m_bSnapPending)
			return;

		InventoryItemComponent item = InventoryItemComponent.Cast(m_Owner.FindComponent(InventoryItemComponent));
		if (!item)
			return;

		m_bSnapPending = false;
		item.PlaceOnGround();
	}
}
