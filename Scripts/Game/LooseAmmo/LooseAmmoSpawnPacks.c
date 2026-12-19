//! Gives every freshly spawned player a few ammunition packs for the caliber of
//! their primary weapon.
//!
//! How many packs are given is configured by the mission header property
//! `m_iLooseAmmoPacks` (see SCR_MissionHeader): 0 disables the packs.
//!
//! The packs are inserted a moment after the spawn so that they never get in the
//! way of the character loadout or of anything else the spawn puts into the
//! inventory. When there is no room for a pack it is simply left on the ground.
modded class SCR_BaseGameMode
{
	protected const string AMMO_PACK_545x39	= "{6ACB0C71AA000102}Prefabs/Items/AmmoPack/AmmoPack_545x39.et";
	protected const string AMMO_PACK_556x45	= "{6ACB0C71AA000101}Prefabs/Items/AmmoPack/AmmoPack_556x45.et";
	protected const string AMMO_PACK_762x39	= "{6ACB0C71AA000103}Prefabs/Items/AmmoPack/AmmoPack_762x39.et";
	protected const string AMMO_PACK_762x51	= "{6ACB0C71AA000104}Prefabs/Items/AmmoPack/AmmoPack_762x51.et";
	protected const string AMMO_PACK_762x54	= "{6ACB0C71AA000105}Prefabs/Items/AmmoPack/AmmoPack_762x54.et";
	protected const string AMMO_PACK_9x18	= "{6ACB0C71AA000107}Prefabs/Items/AmmoPack/AmmoPack_9x18.et";
	protected const string AMMO_PACK_9x19	= "{6ACB0C71AA000106}Prefabs/Items/AmmoPack/AmmoPack_9x19.et";
	protected const string AMMO_PACK_127x99	= "{7D1E5A9C000000A2}Prefabs/Items/AmmoPack/AmmoPack_127x99.et";
	protected const string AMMO_PACK_127x108	= "{7D1E5A9C000000A3}Prefabs/Items/AmmoPack/AmmoPack_127x108.et";

	//! fallback when the scenario does not use a mission header
	protected const int SPAWN_PACK_DEFAULT_COUNT	= 2;
	//! wait this long before the first attempt so the loadout is fully spawned
	protected const int SPAWN_PACK_FIRST_DELAY		= 250;
	//! retry interval while the weapon or its magazine is not available yet
	protected const int SPAWN_PACK_RETRY_DELAY		= 400;
	protected const int SPAWN_PACK_MAX_ATTEMPTS		= 10;

	//------------------------------------------------------------------------------------------------
	override void OnPlayerSpawned(int playerId, IEntity controlledEntity)
	{
		super.OnPlayerSpawned(playerId, controlledEntity);

		if (!Replication.IsServer())
			return;

		int count = GetSpawnAmmoPackCount();
		if (count <= 0)
			return;

		GetGame().GetCallqueue().CallLater(TryGiveSpawnAmmoPacks, SPAWN_PACK_FIRST_DELAY, false, controlledEntity, count, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Number of packs configured by the mission header, 0 when they are disabled.
	protected int GetSpawnAmmoPackCount()
	{
		SCR_MissionHeader header = SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
		if (!header)
			return SPAWN_PACK_DEFAULT_COUNT;

		return header.m_iLooseAmmoPacks;
	}

	//------------------------------------------------------------------------------------------------
	protected void TryGiveSpawnAmmoPacks(IEntity entity, int count, int attempt)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character)
			return;

		ResourceName packPrefab = GetAmmoPackForPrimaryWeapon(character);
		if (packPrefab.IsEmpty())
		{
			// weapon or magazine not available yet - try again in a moment
			if (attempt < SPAWN_PACK_MAX_ATTEMPTS)
				GetGame().GetCallqueue().CallLater(TryGiveSpawnAmmoPacks, SPAWN_PACK_RETRY_DELAY, false, entity, count, attempt + 1);
			return;
		}

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller)
			return;

		SCR_InventoryStorageManagerComponent storage = SCR_InventoryStorageManagerComponent.Cast(controller.GetInventoryStorageManager());
		if (!storage)
			return;

		for (int i = 0; i < count; i++)
		{
			IEntity pack = SpawnAmmoPack(packPrefab, character);
			if (!pack)
				continue;

			// out of room - the pack and the following ones stay at the player's feet
			if (!storage.TryInsertItem(pack, EStoragePurpose.PURPOSE_DEPOSIT))
				return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Ammunition pack matching the caliber of the character's primary weapon,
	//! empty when the character has no supported weapon.
	protected ResourceName GetAmmoPackForPrimaryWeapon(SCR_ChimeraCharacter character)
	{
		// weapon the character spawned with
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (controller)
		{
			BaseWeaponManagerComponent weaponManager = controller.GetWeaponManagerComponent();
			if (weaponManager)
			{
				ResourceName pack = GetAmmoPackForWeapon(weaponManager.GetCurrentWeapon());
				if (!pack.IsEmpty())
					return pack;
			}
		}

		// fallback: any weapon carried by the character, long guns first
		if (!controller)
			return "";

		SCR_InventoryStorageManagerComponent storage = SCR_InventoryStorageManagerComponent.Cast(controller.GetInventoryStorageManager());
		if (!storage)
			return "";

		array<IEntity> items = {};
		storage.GetItems(items);

		BaseWeaponComponent handgun;
		foreach (IEntity item : items)
		{
			BaseWeaponComponent weapon = BaseWeaponComponent.Cast(item.FindComponent(BaseWeaponComponent));
			if (!weapon)
				continue;

			ResourceName pack = GetAmmoPackForWeapon(weapon);
			if (pack.IsEmpty())
				continue;

			if (weapon.GetWeaponType() == EWeaponType.WT_HANDGUN)
			{
				if (!handgun)
					handgun = weapon;

				continue;
			}

			return pack;
		}

		return GetAmmoPackForWeapon(handgun);
	}

	//------------------------------------------------------------------------------------------------
	protected ResourceName GetAmmoPackForWeapon(BaseWeaponComponent weapon)
	{
		if (!weapon)
			return "";

		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (!muzzle)
			return "";

		BaseMagazineComponent magazine = muzzle.GetMagazine();
		if (!magazine)
			return "";

		return GetAmmoPackForAmmoType(magazine.GetAmmoType());
	}

	//------------------------------------------------------------------------------------------------
	//! Maps a projectile prefab ("Ammo_556x45_Ball_M855.et") to the matching pack.
	protected ResourceName GetAmmoPackForAmmoType(ResourceName ammoType)
	{
		string path = ammoType;
		if (path.IsEmpty())
			return "";

		if (path.Contains("545x39"))
			return AMMO_PACK_545x39;

		if (path.Contains("556x45"))
			return AMMO_PACK_556x45;

		if (path.Contains("762x39"))
			return AMMO_PACK_762x39;

		if (path.Contains("762x51"))
			return AMMO_PACK_762x51;

		if (path.Contains("762x54"))
			return AMMO_PACK_762x54;

		if (path.Contains("9x18"))
			return AMMO_PACK_9x18;

		if (path.Contains("9x19"))
			return AMMO_PACK_9x19;

		if (path.Contains("127x99"))
			return AMMO_PACK_127x99;

		if (path.Contains("127x108"))
			return AMMO_PACK_127x108;

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnAmmoPack(ResourceName prefab, IEntity character)
	{
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = character.GetOrigin() + "0 0.6 0";

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform = transform;

		return GetGame().SpawnEntityPrefabEx(prefab, false, null, params);
	}
}
