[EntityEditorProps(category: "GameScripted/Gadgets", description: "Ammunition pack that unpacks into loose ammunition")]
class LooseAmmoPackComponentClass : SCR_ConsumableItemComponentClass
{
}

//! Ammunition pack that unpacks into loose ammunition even when the inventory is full.
//!
//! Vanilla SCR_ConsumableItemComponent applies its effect only when the item use
//! event reports success and the character owner is still known. When there is no
//! room in the inventory, the engine moves the pack from the hand straight to the
//! ground instead of returning it to a storage: the gadget component drops its
//! character owner at that moment (EGadgetMode.ON_GROUND) and the vanilla code then
//! silently returns, so the pack just ends up on the floor and nothing is unpacked.
//!
//! This component remembers the character that used the pack and runs the normal
//! consumable path anyway. As a safety net it also unpacks a pack that was used and
//! then left lying on the ground by the engine.
class LooseAmmoPackComponent : SCR_ConsumableItemComponent
{
	//! Delay before the safety net checks whether the pack is still on the ground.
	protected const float FALLBACK_DELAY = 0.2;

	//! Last character that held the pack. Kept because m_CharacterOwner is
	//! cleared when the engine moves the pack to the ground.
	protected ChimeraCharacter m_LastUser;

	protected bool m_bUseStarted;
	protected bool m_bUnpacked;

	//------------------------------------------------------------------------------------------------
	override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(charOwner);
		if (character)
			m_LastUser = character;

		super.ModeSwitch(mode, charOwner);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnUseBegan(IEntity item, ItemUseParameters animParams)
	{
		m_bUseStarted = true;
		super.OnUseBegan(item, animParams);
	}

	//------------------------------------------------------------------------------------------------
	override void ModeClear(EGadgetMode mode)
	{
		// The pack is leaving the hand after being used. If the engine dropped it
		// to the ground (no room in the inventory), unpack it.
		if (mode == EGadgetMode.IN_HAND && m_bUseStarted && !m_bUnpacked && m_LastUser && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(UnpackFromGround, FALLBACK_DELAY);

		super.ModeClear(mode);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnApplyToCharacter(IEntity item, bool successful, ItemUseParameters animParams)
	{
		bool ownerLost = !m_CharacterOwner && m_LastUser;
		bool droppedToGround = GetMode() == EGadgetMode.ON_GROUND && m_LastUser;

		Print("[LA-Unpack] use finished: successful=" + successful + ", ownerLost=" + ownerLost + ", onGround=" + droppedToGround);

		// The pack was dropped instead of being returned to the inventory because
		// there was no room for it. The use itself did complete, so unpack it.
		if (!successful && (ownerLost || droppedToGround))
			successful = true;

		if (ownerLost)
			m_CharacterOwner = m_LastUser;

		super.OnApplyToCharacter(item, successful, animParams);

		// Vanilla deletes the pack on success; remember that it was unpacked.
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted())
			m_bUnpacked = true;
	}

	//------------------------------------------------------------------------------------------------
	//! Safety net for packs that were used but left on the ground by the engine
	//! before the vanilla use event could be handled.
	protected void UnpackFromGround()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || m_bUnpacked || !m_LastUser)
			return;

		// Only packs that actually ended up on the ground.
		if (GetMode() != EGadgetMode.ON_GROUND)
			return;

		if (!m_ConsumableEffect)
			return;

		Print("[LA-Unpack] pack stayed on the ground after use, unpacking it");

		m_bUnpacked = true;
		m_CharacterOwner = m_LastUser;
		m_ConsumableEffect.ApplyEffect(m_LastUser, m_LastUser, owner, null);

		owner = GetOwner();
		if (owner && !owner.IsDeleted())
			RplComponent.DeleteRplEntity(owner, false);
	}
}
