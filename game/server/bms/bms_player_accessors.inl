// The Win32 server defines these with the class. Other servers keep the
// out-of-line definitions in bms_player_shared.cpp.
#ifdef BMS_WIN32_SERVER
#define BMS_PLAYER_ACCESSOR inline
#else
#define BMS_PLAYER_ACCESSOR
#endif

BMS_PLAYER_ACCESSOR CAI_Expresser *CBlackMesaPlayer::GetExpresser()
{
	return m_pExpresser;
}

BMS_PLAYER_ACCESSOR CMultiplayer_Expresser *CBlackMesaPlayer::GetMultiplayerExpresser()
{
	return m_pExpresser;
}

BMS_PLAYER_ACCESSOR float CBlackMesaPlayer::GetSpawnTime() const
{
	return m_flSpawnTime;
}

BMS_PLAYER_ACCESSOR bool CBlackMesaPlayer::UsesSpawnpointWeapons() const
{
	return m_bUsesSpawnpointWeapons;
}

BMS_PLAYER_ACCESSOR void CBlackMesaPlayer::SetUsesSpawnpointWeapons( bool bUses )
{
	m_bUsesSpawnpointWeapons = bUses;
}

// The most armour a player can have. Change it here, the console has no setting for it.
BMS_PLAYER_ACCESSOR int CBlackMesaPlayer::GetMaxBattery() const
{
	return 100;
}

BMS_PLAYER_ACCESSOR int CBlackMesaPlayer::GetAutoBalanceScore() const
{
	return m_iAutoBalanceScore;
}

BMS_PLAYER_ACCESSOR bool CBlackMesaPlayer::ModeWantsSpectatorGUI( int iMode )
{
	return true;
}

BMS_PLAYER_ACCESSOR void CBlackMesaPlayer::SuspendUse( float flDuration )
{
	m_flTimeUseSuspended = gpGlobals->curtime + flDuration;
}

BMS_PLAYER_ACCESSOR const char *CBlackMesaPlayer::GetBurnPainSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.BurnPain" : "HL2Player.BurnPain";
}

BMS_PLAYER_ACCESSOR const char *CBlackMesaPlayer::GetFallPainSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.FallDamage" : "Player.FallDamage";
}

BMS_PLAYER_ACCESSOR const char *CBlackMesaPlayer::GetDrownStartSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.Drownstart" : "Player.Drownstart";
}

BMS_PLAYER_ACCESSOR const char *CBlackMesaPlayer::GetDrownContinueSound( void )
{
	return ( g_pGameRules && g_pGameRules->IsMultiplayer() ) ? "Multiplayer.DrownContinue" : "Player.Drowncontinue";
}

#undef BMS_PLAYER_ACCESSOR
