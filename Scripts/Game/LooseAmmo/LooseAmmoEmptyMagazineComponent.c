class LooseAmmoEmptyMagazineComponentClass : ScriptComponentClass
{
}

//! Returns an empty magazine to its owner instead of losing it.
//!
//! A magazine that is unloaded while empty is handled entirely by the engine:
//! it is either thrown on the ground or, when the magazine prefab has
//! "DeleteWhenEmpty" set, deleted on the spot. The engine does not offer a way
//! to keep the magazine, so this component sits on Magazine_Base.et next to
//! "DeleteWhenEmpty 1" (see Prefabs/Weapons/Core/Magazine_Base.et) and receives
//! the OnDelete callback. It then spawns an empty copy of the same magazine
//! prefab and gives it to the character that just unloaded it. When the
//! inventory has no room, the copy is left on the ground next to that
//! character.
class LooseAmmoEmptyMagazineComponent : ScriptComponent
{
	//! Only a character this close to the deleted magazine receives the copy.
	[Attribute("3", params: "0.5 inf 0.1", desc: "Maximum distance between a deleted empty magazine and the character that receives a copy of it, in meters.")]
	protected float m_fSearchRadius;

	//! Distance from the character origin to the ground, used when the copy has
	//! to stay in the world.
	protected const float GROUND_OFFSET = 0.05;

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (!Replication.IsServer() || !owner)
			return;

		BaseMagazineComponent magazine = BaseMagazineComponent.Cast(owner.FindComponent(BaseMagazineComponent));
		if (!magazine)
			return;

		// Magazines are deleted empty only; anything else was never "unloaded".
		if (magazine.GetAmmoCount() > 0)
			return;

		// Loose ammunition stacks are magazines too. They are consumed by
		// repacking and have to disappear, not come back.
		if (LooseAmmoMagazineWell.Cast(magazine.GetMagazineWell()))
			return;

		ResourceName prefabName = SCR_ResourceNameUtils.GetPrefabName(owner);
		if (prefabName.IsEmpty())
			return;

		RestoreMagazine(prefabName, owner.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreMagazine(ResourceName prefabName, vector position)
	{
		SCR_ChimeraCharacter character = FindNearestPlayer(position);
		if (!character || character.IsDeleted())
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller)
			return;

		SCR_InventoryStorageManagerComponent storage = SCR_InventoryStorageManagerComponent.Cast(controller.GetInventoryStorageManager());
		if (!storage)
			return;

		// Spawn at the character's feet, not at hand height, and lying on its
		// side. A freshly spawned item is not always simulated right away, and
		// then it would hang in the air in its spawn pose.
		vector groundPosition = character.GetOrigin();
		groundPosition[0] = position[0];
		groundPosition[2] = position[2];
		groundPosition[1] = groundPosition[1] + GROUND_OFFSET;

		vector rotation[3];
		Math3D.AnglesToMatrix("0 0 90", rotation);

		vector transform[4];
		transform[0] = rotation[0];
		transform[1] = rotation[1];
		transform[2] = rotation[2];
		transform[3] = groundPosition;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform = transform;

		IEntity magazine = GetGame().SpawnEntityPrefabEx(prefabName, false, null, params);
		if (!magazine)
			return;

		BaseMagazineComponent magazineComponent = BaseMagazineComponent.Cast(magazine.FindComponent(BaseMagazineComponent));
		if (magazineComponent)
			magazineComponent.SetAmmoCount(0);

		// With no room in the inventory the copy simply stays on the ground.
		storage.TryInsertItem(magazine, EStoragePurpose.PURPOSE_DEPOSIT);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the player character closest to the given position, or null
	protected SCR_ChimeraCharacter FindNearestPlayer(vector position)
	{
		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);

		SCR_ChimeraCharacter nearestCharacter;
		float nearestDistanceSq = m_fSearchRadius * m_fSearchRadius;

		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId));
			if (!character)
				continue;

			float distanceSq = vector.DistanceSq(character.GetOrigin(), position);
			if (distanceSq > nearestDistanceSq)
				continue;

			nearestDistanceSq = distanceSq;
			nearestCharacter = character;
		}

		return nearestCharacter;
	}
}
