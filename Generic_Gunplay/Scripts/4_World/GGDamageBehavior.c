modded class Weapon_Base
{
	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		GGSettings settings = GetGGConfigManager().GetSettings();
		if (settings && !settings.EnableWeaponGeometryDamage && damageType == DamageType.FIRE_ARM)
		{
			GGDebug.Count(8, "DAMAGE", "weapon_firearm_damage_blocked", 10000);
			return false;
		}
		return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

}

modded class MagazineStorage : Magazine
{
	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		GGSettings settings = GetGGConfigManager().GetSettings();
		if (settings && !settings.EnableWeaponGeometryDamage && damageType == DamageType.FIRE_ARM)
		{
			GGDebug.Count(8, "DAMAGE", "magazine_firearm_damage_blocked", 10000);
			return false;
		}
		return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}
}
