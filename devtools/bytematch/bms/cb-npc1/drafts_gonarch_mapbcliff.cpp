// Draft of CNPC_Gonarch::SelectScheduleMapBCliff (near: block layout differs; adding it perturbs
// CanMoveToPoint's label alignment, so the TU keeps the stub for now).
int CNPC_Gonarch::SelectScheduleMapBCliff()
{
	myParams.bDisableTheDisablingOfHeavyDmgInterruptDisable = true;

	if ( m_iDeathTaunt != 1 )
	{
		if ( HasCondition( COND_ENEMY_DEAD ) || UTIL_GetLocalPlayer()->IsDead() )
			return IsCurSchedule( SCHED_GONARCH_ROAR ) ? SCHED_GONARCH_TAUNT : SCHED_GONARCH_ROAR;
	}

	if ( !HasCondition( COND_SEE_PLAYER ) )
		return SCHED_GONARCH_IDLE_NOLOOP;

	if ( HasCondition( COND_GONARCH_ROAR_QUICK ) )
		return SCHED_GONARCH_ROAR_QUICK;

	if ( HasCondition( COND_GONARCH_FLINCH ) )
	{
		if ( gpGlobals->curtime > m_flNextHeavyFlinchTime || RandomInt( 1, 100 ) < 50 )
		{
			m_flNextHeavyFlinchTime = gpGlobals->curtime + sk_gonarch_flinch_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY;
		}

		if ( gpGlobals->curtime > m_flNextRoarTime || RandomInt( 1, 100 ) < 40 )
		{
			m_flNextRoarTime = gpGlobals->curtime + sk_gonarch_flinch_quick_cooldown.GetFloat();
			return SCHED_GONARCH_PHYSICS_DAMAGE_HEAVY_QUICK;
		}
	}

	if ( !HasCondition( COND_GONARCH_TAUNT ) )
		return HasCondition( COND_GONARCH_SPIT ) ? SCHED_GONARCH_SPIT_MORTAR_QUICK : SCHED_ESTABLISH_LINE_OF_FIRE;

	ClearCondition( COND_GONARCH_TAUNT );
	return SCHED_GONARCH_TAUNT;
}
