modded class Weapon_Base
{
	protected ref GGWeaponStatsManager m_GGStatsManager;
	protected bool m_GGStatsDirty = true;
	protected string m_GGLastFireMode;
	protected int m_GGConfigRevision = -1;
	protected int m_GGAttachmentTreeRevision;
	protected int m_GGLaserCacheAttachmentRevision = -1;
	protected int m_GGLaserCacheConfigRevision = -1;
	protected bool m_GGLaserCacheValue;
	protected bool m_GGModifierRefreshQueued;
	protected int m_GGStatsRevision;
	protected int m_GGAppliedModifierRevision = -1;

#ifdef EXPANSIONMODWEAPONS
	protected ref map<string, bool> m_GGAJLaserClassCache;
	protected int m_GGAJLaserCachedTreeRevision = -1;
	protected bool m_GGAJLaserCachedTreeResult;
#endif

	void Weapon_Base()
	{
		m_GGStatsManager = new GGWeaponStatsManager();
		m_GGLastFireMode = "";
		m_GGAttachmentTreeRevision = 0;
	}

	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);
		GGMarkAttachmentTreeDirty();
		if (item)
		{
			string message = "Attached " + item.GetType() + " to " + GetType() + " slot=" + slot_name;
			GGDebug.Log(8, "ATTACHMENT", message);
			GGDebug.ClientState(8, "ATTACHMENT", "weapon_" + GGUtil.Key(GetType()) + "_slot_" + GGUtil.Key(slot_name), item.GetType(), message);
		}
	}

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);
		GGMarkAttachmentTreeDirty();
		string itemType = "unknown";
		if (item) itemType = item.GetType();
		string message = "Detached " + itemType + " from " + GetType() + " slot=" + slot_name;
		GGDebug.Log(8, "ATTACHMENT", message);
		GGDebug.ClientState(8, "ATTACHMENT", "weapon_" + GGUtil.Key(GetType()) + "_slot_" + GGUtil.Key(slot_name), "empty", message);
	}

	override void OnFireModeChange(int fireMode)
	{
		super.OnFireModeChange(fireMode);
		m_GGStatsDirty = true;
		string modeMessage = "Fire mode changed. weapon=" + GetType() + " index=" + fireMode.ToString();
		GGDebug.Log(7, "WEAPON", modeMessage);
		GGDebug.ClientState(7, "WEAPON", "firemode_" + GGUtil.Key(GetType()), fireMode.ToString(), modeMessage);
		GGEnsureStats();
		GGQueueModifierRefresh();

	}

#ifdef EXPANSIONMODWEAPONS
	override void UpdateLaser()
	{
		if (!g_Game) return;
		if (g_Game.IsServer() && g_Game.IsMultiplayer()) return;
		int treeRevision = GetGGAttachmentTreeRevision();
		if (m_GGAJLaserCachedTreeRevision != treeRevision)
		{
			m_GGAJLaserCachedTreeResult = GGContainsAJLaserBox(this);
			m_GGAJLaserCachedTreeRevision = treeRevision;
		}
		if (m_GGAJLaserCachedTreeResult) return;
		super.UpdateLaser();
	}

	protected bool GGContainsAJLaserBox(EntityAI root, int depth = 0)
	{
		if (!root || depth > 8) return false;
		ItemBase item = ItemBase.Cast(root);
		if (item && GGIsAJLaserBox(item)) return true;
		if (!root.GetInventory()) return false;

		for (int i = 0; i < root.GetInventory().AttachmentCount(); i++)
		{
			EntityAI attachment = root.GetInventory().GetAttachmentFromIndex(i);
			if (GGContainsAJLaserBox(attachment, depth + 1)) return true;
		}
		return false;
	}

	protected bool GGIsAJLaserBox(ItemBase item)
	{
		if (!item || !g_Game) return false;
		if (!m_GGAJLaserClassCache) m_GGAJLaserClassCache = new map<string, bool>;
		string itemKey = GGUtil.Key(item.GetType());
		bool cachedResult;
		if (m_GGAJLaserClassCache.Find(itemKey, cachedResult)) return cachedResult;

		string current = item.GetType();
		for (int depth = 0; depth < 32 && current != ""; depth++)
		{
			if (GGUtil.Key(current) == "ajw_laserbox_base")
			{
				m_GGAJLaserClassCache.Set(itemKey, true);
				GGDebug.Once(8, "LASER", "aj_class_" + itemKey, "Detected AJ laser class " + item.GetType());
				GGDebug.ClientOnce(8, "LASER", "aj_class_" + itemKey, "Detected AJ laser class " + item.GetType());
				return true;
			}
			string parent;
			if (!g_Game.ConfigGetBaseName("CfgVehicles " + current, parent) || parent == current) break;
			current = parent;
		}
		m_GGAJLaserClassCache.Set(itemKey, false);
		return false;
	}
#endif

	void GGMarkStatsDirty()
	{
		m_GGStatsDirty = true;
		GGDebug.Count(9, "CACHE", "weapon_stats_invalidations", 10000);
		GGDebug.ClientCount(9, "CACHE", "weapon_stats_invalidations", 10000);
	}

	void GGMarkAttachmentTreeDirty()
	{
		m_GGAttachmentTreeRevision++;
		m_GGLaserCacheAttachmentRevision = -1;
		GGMarkStatsDirty();
		GGQueueModifierRefresh();
	}

	int GetGGAttachmentTreeRevision()
	{
		return m_GGAttachmentTreeRevision;
	}

	bool GGHasLaserAttachmentCached()
	{
		int configRevision = GetGGConfigManager().GetRuntimeRevision();
		bool attachmentCacheValid = m_GGLaserCacheAttachmentRevision == m_GGAttachmentTreeRevision;
		bool configCacheValid = m_GGLaserCacheConfigRevision == configRevision;
		if (attachmentCacheValid && configCacheValid) return m_GGLaserCacheValue;

		m_GGLaserCacheValue = GGWeaponAttachmentQueries.ScanHasLaser(this);
		m_GGLaserCacheAttachmentRevision = m_GGAttachmentTreeRevision;
		m_GGLaserCacheConfigRevision = configRevision;
		return m_GGLaserCacheValue;
	}

	void GGQueueModifierRefresh()
	{
		if (m_GGModifierRefreshQueued || !g_Game || !GGShouldApplyGunplay()) return;
		m_GGModifierRefreshQueued = true;
		g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).Call(GGApplyQueuedModifierRefresh);
	}

	protected void GGApplyQueuedModifierRefresh()
	{
		m_GGModifierRefreshQueued = false;
		GGRefreshPropertyModifiers();
	}

	void GGRefreshPropertyModifiers()
	{
		if (!g_Game || !GGShouldApplyGunplay()) return;
		GGEnsureStats();
		if (m_GGAppliedModifierRevision == m_GGStatsRevision || !GetPropertyModifierObject()) return;
		GetPropertyModifierObject().UpdateModifiers();
		m_GGAppliedModifierRevision = m_GGStatsRevision;
		PlayerBase player = PlayerBase.Cast(GetHierarchyRootPlayer());
		if (player && player.GetItemInHands() == this)
		{
			if (player.GetAimingModel()) player.GetAimingModel().GGRefreshWeaponSway(this);
			GGCameraTransitions.Update(player);
		}
	}

	void GGEnsureStats()
	{
		int configRevision = GetGGConfigManager().GetRuntimeRevision();
		if (configRevision != m_GGConfigRevision)
		{
			m_GGConfigRevision = configRevision;
			m_GGStatsDirty = true;
		}

		string currentMode = GetCurrentModeName(GetCurrentMuzzle());
		if (currentMode != m_GGLastFireMode)
		{
			m_GGLastFireMode = currentMode;
			m_GGStatsDirty = true;
		}
		if (!m_GGStatsDirty) return;
		if (!m_GGStatsManager) m_GGStatsManager = new GGWeaponStatsManager();
		GGDebug.Log(8, "CACHE", "Recalculating weapon stats. weapon=" + GetType() + " revision=" + m_GGConfigRevision.ToString() + " mode=" + currentMode);
		m_GGStatsManager.Calculate(this);
		m_GGStatsRevision++;
		m_GGStatsDirty = false;
	}

	bool GGShouldApplyGunplay()
	{
		return GetGGConfigManager().GetWeapon(GetType()) != null;
	}

	GGResolvedWeaponStats GetGGResolvedStats()
	{
		GGEnsureStats();
		if (m_GGStatsManager) return m_GGStatsManager.GetStats();
		return null;
	}

	float GetGGWeaponRecoilModifier()
	{
		if (!GGShouldApplyGunplay()) return 1.0;
		GGResolvedWeaponStats stats = GetGGResolvedStats();
		if (stats) return stats.Recoil;
		return 1.0;
	}

	float GetGGAimingSwayModifier()
	{
		if (!GGShouldApplyGunplay()) return 1.0;
		GGResolvedWeaponStats stats = GetGGResolvedStats();
		if (!stats) return 1.0;
		return stats.EffectiveSway;
	}

	float GetGGAimingSwaySpeedModifier()
	{
		if (!GGShouldApplyGunplay()) return 1.0;
		GGResolvedWeaponStats stats = GetGGResolvedStats();
		if (!stats) return 1.0;
		return stats.EffectiveSwaySpeed;
	}

	float GetGGAimSpeedModifier()
	{
		if (!GGShouldApplyGunplay()) return 1.0;
		GGResolvedWeaponStats stats = GetGGResolvedStats();
		if (stats) return stats.ADS;
		return 1.0;
	}

	float GetGGHipFireModifier()
	{
		if (!GGShouldApplyGunplay()) return 1.0;
		GGResolvedWeaponStats stats = GetGGResolvedStats();
		if (stats) return stats.HipFire;
		return 1.0;
	}

	int GetGGOpticEnterDelay()
	{
		return GGUtil.OpticEnterDelayMs(GetGGAimSpeedModifier());
	}

	int GetGGOpticEnterActionDelay()
	{
		return Math.Max(0, GetGGOpticEnterDelay() - 700);
	}
}

modded class ItemBase
{
	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);
		GGInvalidateOwningWeaponStats();
	}

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);
		GGInvalidateOwningWeaponStats();
	}

	protected void GGInvalidateOwningWeaponStats()
	{
		EntityAI parent = GetHierarchyParent();
		for (int depth = 0; parent && depth < 32; depth++)
		{
			Weapon_Base weapon = Weapon_Base.Cast(parent);
			if (weapon)
			{
				weapon.GGMarkAttachmentTreeDirty();
				return;
			}
			parent = parent.GetHierarchyParent();
		}
	}
}
