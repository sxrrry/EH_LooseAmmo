//! Unpacks an ammunition pack into loose ammunition.
//!
//! The pack is a consumable gadget: the player takes it in hand and uses it.
//! On completion the configured loose ammunition prefab is spawned and put into
//! the user's inventory. When there is no room, it is placed on the ground in
//! front of the player instead of being left inside their body. The pack itself
//! is removed by SCR_ConsumableItemComponent after use.
[BaseContainerProps()]
class LooseAmmoUnpackEffect : SCR_ConsumableEffectBase
{
	//! Loose ammunition stack that this pack unpacks into.
	[Attribute("", UIWidgets.ResourceNamePicker, "Loose ammunition prefab received when the pack is unpacked.", "et")]
	protected ResourceName m_sAmmoPrefab;

	//! How far in front of the player the stack is spawned. A stack that fits in
	//! the inventory is moved there immediately; one that does not stays at this
	//! spot on the ground where the player can see and pick it up.
	[Attribute("1", params: "0.2 3 0.1", desc: "Distance in front of the player where the loose ammunition is spawned, in meters.")]
	protected float m_fDropDistance;

	//! Spawn height above the character origin so the item is not created inside
	//! the ground and can settle with the usual ground placement.
	protected const float DROP_HEIGHT = 0.15;

	protected const string LOG_PREFIX = "[LA-Unpack] ";

	//------------------------------------------------------------------------------------------------
	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams)
	{
		if (m_sAmmoPrefab.IsEmpty())
		{
			Print(LOG_PREFIX + "no loose ammunition prefab configured", LogLevel.ERROR);
			return;
		}

		if (!Replication.IsServer())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			Print(LOG_PREFIX + "user is not a character", LogLevel.ERROR);
			return;
		}

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller)
		{
			Print(LOG_PREFIX + "character has no controller", LogLevel.ERROR);
			return;
		}

		SCR_InventoryStorageManagerComponent storage = SCR_InventoryStorageManagerComponent.Cast(controller.GetInventoryStorageManager());
		if (!storage)
		{
			Print(LOG_PREFIX + "character has no storage manager", LogLevel.ERROR);
			return;
		}

		// Spawn in front of the player, not at the character origin: a freshly
		// spawned item that stays in the world must be visible and reachable.
		vector characterTransform[4];
		character.GetTransform(characterTransform);

		vector position = characterTransform[3] + characterTransform[2] * m_fDropDistance;
		position[1] = position[1] + DROP_HEIGHT;

		vector spawnTransform[4];
		Math3D.MatrixIdentity4(spawnTransform);
		spawnTransform[3] = position;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform = spawnTransform;

		IEntity ammo = GetGame().SpawnEntityPrefabEx(m_sAmmoPrefab, false, null, params);
		if (!ammo)
		{
			Print(LOG_PREFIX + "could not spawn " + m_sAmmoPrefab, LogLevel.ERROR);
			return;
		}

		if (storage.TryInsertItem(ammo, EStoragePurpose.PURPOSE_DEPOSIT))
			return;

		// No room: keep the stack on the ground where it was spawned. The first
		// placement is done right away, the stack component keeps retrying for
		// freshly spawned items that are not simulated yet.
		GetGame().GetCallqueue().CallLater(PlaceStackOnGround, 100, false, ammo);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlaceStackOnGround(IEntity ammo)
	{
		if (!ammo || ammo.IsDeleted())
			return;

		// Somebody picked it up in the meantime.
		if (ammo.GetParent())
			return;

		InventoryItemComponent itemComponent = InventoryItemComponent.Cast(ammo.FindComponent(InventoryItemComponent));
		if (!itemComponent)
			return;

		itemComponent.PlaceOnGround();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason = SCR_EConsumableFailReason.NONE)
	{
		return !m_sAmmoPrefab.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	override bool UpdateAnimationCommands(IEntity user)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		CharacterAnimationComponent animationComponent = character.GetAnimationComponent();
		if (!animationComponent)
			return false;

		m_iPlayerApplyToSelfCmdId = animationComponent.BindCommand("CMD_HealSelf");
		m_iPlayerApplyToOtherCmdId = animationComponent.BindCommand("CMD_HealOther");

		return m_iPlayerApplyToSelfCmdId >= 0;
	}
}
