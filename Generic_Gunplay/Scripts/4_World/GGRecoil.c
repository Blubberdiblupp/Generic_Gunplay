modded class RecoilBase
{
	override vector GetRecoilModifier(Weapon_Base weapon)
	{
		if (weapon)
		{
			weapon.GGRefreshPropertyModifiers();
			if (GGDebug.Enabled(10))
			{
				GGDebug.Count(10, "WEAPON", "recoil_objects_" + GGUtil.Key(weapon.GetType()), 10000);
				GGDebug.ClientCount(10, "WEAPON", "recoil_objects_" + GGUtil.Key(weapon.GetType()), 10000);
			}
		}
		return super.GetRecoilModifier(weapon);
	}
}
