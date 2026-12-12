//-----------------------------------------------------------------------------
// Little enumeration class used to try touching all triggers
//-----------------------------------------------------------------------------
class CTouchLinks_ClientSide : public IPartitionEnumerator
{
public:
	CTouchLinks_ClientSide( IClientEntity *pEnt, const Vector* pPrevAbsOrigin, bool accurateBboxTriggerChecks ) : m_TouchedEntities( 8, 8 )
	{
		m_pEnt = pEnt;
		m_pCollide = pEnt->GetCollideable();
		m_nRequiredTriggerFlags = m_pCollide->GetRequiredTriggerFlags();
		Assert( m_pCollide );

		Vector vecMins, vecMaxs;
		CM_GetCollideableTriggerTestBox( m_pCollide, &vecMins, &vecMaxs, accurateBboxTriggerChecks );
		const Vector &vecStart = m_pCollide->GetCollisionOrigin();

		if (pPrevAbsOrigin)
		{
			m_Ray.Init( *pPrevAbsOrigin, vecStart, vecMins, vecMaxs );
		}
		else
		{
			m_Ray.Init( vecStart, vecStart, vecMins, vecMaxs );
		}
	}

	IterationRetval_t EnumElement( IHandleEntity *pHandleEntity )
	{
#ifndef DEDICATED
		if ( !m_nRequiredTriggerFlags )
			return ITERATION_CONTINUE;
		// Static props should never be in the trigger list
		Assert( !StaticPropMgr()->IsStaticProp( pHandleEntity ) );

		IClientUnknown *pUnk = static_cast<IClientUnknown*>( pHandleEntity );
		Assert( pUnk );

		// Convert the IHandleEntity to an edict_t*...
		// Context is the thing we're testing everything against
		IClientEntity *pTriggerEntity = pUnk->GetIClientEntity();

		// Can't bump against itself
		if ( pTriggerEntity == m_pEnt )
			return ITERATION_CONTINUE;

		// Hmmm.. everything in this list should be a trigger....
		ICollideable *pTriggerCollideable = pTriggerEntity->GetCollideable();
		int nTriggerSolidFlags = pTriggerCollideable->GetSolidFlags();
		if ( (nTriggerSolidFlags & m_nRequiredTriggerFlags) == m_nRequiredTriggerFlags )
		{
			if ( pTriggerCollideable->GetSolidFlags() & FSOLID_USE_TRIGGER_BOUNDS )
			{
				Vector vecTriggerMins, vecTriggerMaxs;
				pTriggerCollideable->WorldSpaceTriggerBounds( &vecTriggerMins, &vecTriggerMaxs );
				if ( !IsBoxIntersectingRay( vecTriggerMins, vecTriggerMaxs, m_Ray ) )
				{
					return ITERATION_CONTINUE;
				}
			}
			else
			{
				trace_t tr;
				g_pEngineTraceClient->ClipRayToCollideable( m_Ray, MASK_SOLID, pTriggerCollideable, &tr );
				if ( !(tr.contents & MASK_SOLID) )
					return ITERATION_CONTINUE;
			}
		}

		m_TouchedEntities.AddToTail( pTriggerEntity );
#endif

		return ITERATION_CONTINUE;
	}

	void HandleTouchedEntities()
	{
#ifndef DEDICATED
		for ( int i = 0; i < m_TouchedEntities.Count(); ++i )
		{
			g_ClientDLL->MarkEntitiesAsTouching( m_TouchedEntities[i], m_pEnt );
		}
#endif
	}

	Ray_t m_Ray;

private:
	IClientEntity *m_pEnt;
	ICollideable *m_pCollide;
	uint m_nRequiredTriggerFlags;
	CUtlVector< IClientEntity* > m_TouchedEntities;
};
