//! Mission header settings of the Loose Ammo addon.
//!
//! Add the property to the scenario config to change it:
//!
//!		SCR_MissionHeader MyMission : "{...}Missions/MyMission.conf" {
//!			m_iLooseAmmoPacks 2
//!		}
//!
//! or override it at server start through the server config JSON:
//!
//!		"game": {
//!			"missionHeader": {
//!				"m_iLooseAmmoPacks": 0
//!			}
//!		}
modded class SCR_MissionHeader
{
	//! How many ammunition packs every player receives on spawn for the caliber
	//! of their primary weapon. 0 disables the packs completely.
	[Attribute("2", UIWidgets.SpinBox, "Ammunition packs given to every player on spawn, matching the caliber of their primary weapon. 0 disables the packs.", "0 30 1")]
	int m_iLooseAmmoPacks = 2;
}
