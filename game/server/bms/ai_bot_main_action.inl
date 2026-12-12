// The Win32 server compiles the root action in ai_bot_behavior.cpp.
//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotMainAction::OnInjured( CBotAI *me, const CTakeDamageInfo &info )
{
	me->GetVisionInterface()->AddKnownEntity( info.GetAttacker() );
	return TryContinue();
}

//-----------------------------------------------------------------------------
const CKnownEntity *CBotMainAction::SelectMoreDangerousThreat( const INextBot *me, const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const
{
	CBotAI *bot = static_cast< CBotAI * >( me->GetEntity() );
	return bot->SelectMoreDangerousThreat( subject, threat1, threat2 );
}

//-----------------------------------------------------------------------------
QueryResultType CBotMainAction::ShouldAttack( const INextBot *me, const CKnownEntity *them ) const
{
	return ANSWER_YES;
}

//-----------------------------------------------------------------------------
Action< CBotAI > *CBotMainAction::InitialContainedAction( CBotAI *me )
{
	return new CBotTacticalMonitor;
}

//-----------------------------------------------------------------------------
EventDesiredResult< CBotAI > CBotMainAction::OnKilled( CBotAI *me, const CTakeDamageInfo &info )
{
	return TryChangeTo( new CBotDead( info ), (EventResultPriorityType)( RESULT_CRITICAL + 1 ), "Dead" );
}

//-----------------------------------------------------------------------------
ActionResult< CBotAI > CBotMainAction::OnStart( CBotAI *me, Action< CBotAI > *priorAction )
{
	if ( !me->IsAlive() )
		return ChangeTo( new CBotDead, "Dead" );

	CBotAIBody *body = me->GetBodyInterface();
	CBotAILocomotion *mover = me->GetLocomotionInterface();

	mover->Stop();
	mover->SetAcceleration( vec3_origin );
	mover->SetVelocity( vec3_origin );

	if ( !body->IsActivity( ACT_IDLE ) )
	{
		body->StartActivity( ACT_IDLE );
	}

	return Continue();
}
