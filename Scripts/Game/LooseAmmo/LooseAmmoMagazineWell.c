//! Magazine well used exclusively by loose-ammunition stacks.
//!
//! No weapon in the game references this well, which prevents a loose ammo
//! stack from ever being inserted into a weapon. The class still has to be a
//! BaseMagazineWell so SCR_MagazineComponent accepts it.
class LooseAmmoMagazineWellClass
{
}

LooseAmmoMagazineWellClass LooseAmmoMagazineWellSource;

class LooseAmmoMagazineWell : BaseMagazineWell
{
}
