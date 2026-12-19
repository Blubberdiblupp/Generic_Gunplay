class GGCameraTransitions
{
	protected static bool s_Active;
	protected static float s_LastDelay;
	protected static float s_FirstToIron;
	protected static float s_FirstToOptics;
	protected static float s_IronToOptics;
	protected static float s_OpticsToIron;

	static void Update(PlayerBase player)
	{
		if (!g_Game || !player || player != PlayerBase.Cast(g_Game.GetPlayer())) return;
		Weapon_Base weapon = Weapon_Base.Cast(player.GetItemInHands());
		if (!weapon || !weapon.GGShouldApplyGunplay())
		{
			Restore();
			return;
		}
		float delay = weapon.GetGGOpticEnterDelay() / 1000.0;
		SetPair(DayZPlayerCameras.DAYZCAMERA_1ST, DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, delay, s_FirstToIron);
		SetPair(DayZPlayerCameras.DAYZCAMERA_1ST, DayZPlayerCameras.DAYZCAMERA_OPTICS, delay, s_FirstToOptics);
		SetPair(DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, DayZPlayerCameras.DAYZCAMERA_OPTICS, delay, s_IronToOptics);
		SetPair(DayZPlayerCameras.DAYZCAMERA_OPTICS, DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, delay, s_OpticsToIron);
		s_LastDelay = delay;
		s_Active = true;
	}

	protected static void SetPair(int from, int to, float delay, inout float previous)
	{
		float current = DayZPlayerCameras.GetTransitionTime(from, to);
		if (!s_Active || current != s_LastDelay) previous = current;
		DayZPlayerCameras.RegisterTransitionTime(from, to, delay, false);
	}

	static void Restore()
	{
		if (!s_Active) return;
		RestorePair(DayZPlayerCameras.DAYZCAMERA_1ST, DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, s_FirstToIron);
		RestorePair(DayZPlayerCameras.DAYZCAMERA_1ST, DayZPlayerCameras.DAYZCAMERA_OPTICS, s_FirstToOptics);
		RestorePair(DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, DayZPlayerCameras.DAYZCAMERA_OPTICS, s_IronToOptics);
		RestorePair(DayZPlayerCameras.DAYZCAMERA_OPTICS, DayZPlayerCameras.DAYZCAMERA_IRONSIGHTS, s_OpticsToIron);
		s_Active = false;
	}

	protected static void RestorePair(int from, int to, float previous)
	{
		if (DayZPlayerCameras.GetTransitionTime(from, to) == s_LastDelay)
			DayZPlayerCameras.RegisterTransitionTime(from, to, previous, false);
	}
}

modded class PlayerBase
{
	override void EEItemOutOfHands(EntityAI item)
	{
		if (g_Game && this == PlayerBase.Cast(g_Game.GetPlayer())) GGCameraTransitions.Restore();
		super.EEItemOutOfHands(item);
	}
}
