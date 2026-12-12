#line 390
bool CTraceFilterCollisionGrenades::ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
{
	if ( !PassServerEntityFilter( pHandleEntity, m_pPassEnt ) )
		return false;

	CBaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
	if ( pEntity )
	{
		if ( pEntity == m_pPassEnt2 )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE )
			return false;
		if ( pEntity->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE )
			return false;
		if ( pEntity->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_DEBRIS )
			return false;
		if ( pEntity->GetCollisionGroup() == COLLISION_GROUP_NONE )
			return false;

		return true;
	}

	return true;
}

#line 418
void ConvertFloatToCString( float flValue, char *pszBuffer, int iBufferSize, int iUnused )
{
	V_snprintf( pszBuffer, iBufferSize, "%f", flValue );
	pszBuffer[iBufferSize - 1] = '\0';

	char *pszDot = strchr( pszBuffer, '.' );
	if ( !pszDot )
		return;

	char *pszEnd = pszBuffer + strlen( pszBuffer ) - 1;
	while ( pszEnd > pszDot && *pszEnd == '0' )
	{
		*pszEnd = '\0';
		pszEnd--;
	}

	if ( pszEnd == pszDot )
		*pszEnd = '\0';
}

#line 439
Vector VecCheckHullThrowTolerance( CBaseEntity *pEdict, const Vector &vecSpot1, const Vector &vecSpot2, const Vector &vecMins, const Vector &vecMaxs, float flSpeed, float flGravityScale, float flTolerance, trace_t *ptr )
{
	Vector vecGrenadeVel = ( vecSpot2 - vecSpot1 );
	float flGravity = sv_gravity.GetFloat() * flGravityScale;

	trace_t tr;
	if ( !ptr )
		ptr = &tr;

	float time = vecGrenadeVel.Length() / flSpeed;

	Vector vecApex = vecSpot1 + ( vecSpot2 - vecSpot1 ) * 0.5f;
	vecApex.z += 0.5f * flGravity * ( time * time ) * 0.25f;

	UTIL_TraceHull( vecSpot1, vecApex, vecMins, vecMaxs, MASK_SOLID, pEdict, COLLISION_GROUP_NONE, ptr );
	if ( ptr->fraction != 1.0f )
	{
		return vec3_origin;
	}
	UTIL_TraceHull( vecApex, vecSpot2, vecMins, vecMaxs, MASK_SOLID_BRUSHONLY, pEdict, COLLISION_GROUP_NONE, ptr );
	if ( ptr->fraction != 1.0f )
	{
		if ( flTolerance <= 0.0f || DotProduct( ptr->endpos - vecSpot2, ptr->endpos - vecSpot2 ) < flTolerance * flTolerance )
			return vec3_origin;
	}

	vecGrenadeVel = vecGrenadeVel * ( 1.0f / time );
	vecGrenadeVel.z += flGravity * time * 0.5f;
	return vecGrenadeVel;
#line 468
}

bool GetBoneMergePosition( CBaseAnimating *pEntity, Vector *pOrigin, QAngle *pAngles, CBaseAnimating *pFollow )
{
	if ( !pEntity )
		return false;

	if ( !pFollow )
	{
		if ( !pEntity->IsFollowingEntity() )
			return false;

		pFollow = pEntity->GetFollowedEntity()->GetBaseAnimating();
	}

#ifdef BMS_WIN32_SERVER
	if ( !pFollow )
		return false;
#else
	if ( pFollow )
#endif
	{
		CStudioHdr *pFollowHdr = pFollow->GetModelPtr();
		CStudioHdr *pHdr = pEntity->GetModelPtr();

		for ( int i = 0; i < pFollowHdr->numbones(); i++ )
		{
			int iBone = Studio_BoneIndexByName( pHdr, pFollowHdr->pBone( i )->pszName() );
			if ( iBone == -1 )
				continue;

			matrix3x4_t followBones[MAXSTUDIOBONES];
#ifdef CLIENT_DLL
			pFollow->SetupBones( followBones, MAXSTUDIOBONES, BONE_USED_BY_ANYTHING, gpGlobals->curtime );
#else
#line 493
			pFollow->SetupBones( followBones, BONE_USED_BY_ANYTHING );
#endif
#line 494

			matrix3x4_t boneLocal, boneLocalInv, boneWorld;
			SetupSingleBoneMatrix( pHdr, pEntity->GetSequence(), 0, iBone, boneLocal );
			MatrixInvert( boneLocal, boneLocalInv );
			ConcatTransforms( followBones[i], boneLocalInv, boneWorld );

			if ( pAngles )
				MatrixAngles( boneWorld, *pAngles );
			if ( pOrigin )
				MatrixGetColumn( boneWorld, 3, *pOrigin );

			return true;
		}
	}

	return false;
}

#ifndef CLIENT_DLL
#line 511
bool GenerateBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pEntity || !pOwner )
		return false;

	vecOrigin.Invalidate();
	angAngles.Invalidate();

	if ( pOwner->IsPlayer() )
	{
#if defined( BMS_WIN32_SERVER ) && !defined( _DEBUG )
		// IsPlayer() above already checked the owner.
		CBaseViewModel *pViewModel = static_cast<CBasePlayer *>( pOwner )->GetViewModel( 0, true );
#else
		CBaseViewModel *pViewModel = ToBasePlayer( pOwner )->GetViewModel( 0, true );
#endif
		pViewModel->SetAbsOrigin( pOwner->EyePosition() );
		pViewModel->SetAbsAngles( pOwner->EyeAngles() );

		if ( GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pViewModel ) )
		{
			Vector vecForward, vecRight, vecUp;
			pOwner->GetVectors( &vecForward, &vecRight, &vecUp );

			Vector vecDelta = vecOrigin - pOwner->EyePosition();
			vecDelta = vecForward * ( DotProduct( vecDelta, vecForward ) * 2.0f )
				+ vecUp * ( DotProduct( vecDelta, vecUp ) * 2.0f )
				+ vecRight * ( DotProduct( vecDelta, vecRight ) * 2.0f )
				+ pOwner->EyePosition();

			trace_t tr;
			UTIL_TraceEntity( pEntity, pOwner->EyePosition(), vecDelta, pEntity->PhysicsSolidMaskForEntity(), &tr );
			vecOrigin = tr.endpos;
			if ( tr.startsolid || tr.allsolid )
				vecOrigin.Invalidate();
		}
	}
	else if ( pOwner->IsNPC() )
	{
		CBaseCombatWeapon *pWeapon = pOwner->MyCombatCharacterPointer()->GetActiveWeapon();
		if ( GetBoneMergePosition( pWeapon, &vecOrigin, &angAngles, pOwner ) )
		{
			pWeapon->SetAbsOrigin( vecOrigin );
			pWeapon->SetAbsAngles( angAngles );
			if ( !GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pWeapon ) )
			{
				vecOrigin.Invalidate();
			}
		}
	}
	else
	{
		if ( GetBoneMergePosition( pEntity, &vecOrigin, &angAngles, pOwner ) )
		{
			for ( CBaseEntity *pFollower = gEntList.FindEntityByClassname( NULL, "phys_bone_follower" ); pFollower;
				pFollower = gEntList.FindEntityByClassname( pFollower, "phys_bone_follower" ) )
			{
				if ( pFollower->GetOwnerEntity() == pOwner )
					PhysDisableEntityCollisions( pFollower, pEntity );
			}
		}
		else
		{
			vecOrigin.Invalidate();
		}
	}

	return vecOrigin.IsValid();
#line 588
}

bool GenerateWeaponTracedBoneMergePosition( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( !pOwner )
		return false;

	vecOrigin = pOwner->EyePosition();
	angAngles = pOwner->EyeAngles();

	Vector vecForward;
	AngleVectors( angAngles, &vecForward );

	vecOrigin = pOwner->EyePosition() - Vector( 0, 0, 10.0f );
	angAngles = pOwner->EyeAngles();

	return true;
}

bool GenerateWeaponTracedBoneMergePositionDentenatorVersion( CBaseAnimating *pEntity, Vector &vecOrigin, QAngle &angAngles, CBaseAnimating *pOwner )
{
	if ( pOwner )
	{
		vecOrigin = pOwner->EyePosition();
		angAngles = pOwner->EyeAngles();

		Vector vecForward;
		AngleVectors( angAngles, &vecForward );

		if ( GenerateBoneMergePosition( pEntity, vecOrigin, angAngles, pOwner ) )
		{
			trace_t tr;
			if ( pOwner->MyCombatCharacterPointer() )
			{
				CTraceFilterSkipTwoEntities filter( pOwner, pOwner->MyCombatCharacterPointer()->GetActiveWeapon(), COLLISION_GROUP_NONE );
				UTIL_TraceLine( pOwner->EyePosition(), vecOrigin, MASK_SHOT, &filter, &tr );
			}
			else
			{
				CTraceFilterSimple filter( pOwner, COLLISION_GROUP_NONE );
				UTIL_TraceLine( pOwner->EyePosition(), vecOrigin, MASK_SHOT, &filter, &tr );
			}

			vecOrigin = tr.endpos;

			vecForward = tr.endpos - tr.startpos;
			if ( !vecForward.IsZero() )
			{
				vecForward.NormalizeInPlace();
				VectorAngles( vecForward, angAngles );
			}
		}
		else
		{
			vecOrigin = pOwner->EyePosition();
			angAngles = pOwner->EyeAngles();
		}

		return true;
	}

	return false;
}

CBaseAnimating *CreateWeaponTracedBoneMergeEntity( const char *pszClassname, CBaseAnimating *pOwner )
{
	if ( pOwner )
	{
		CBaseEntity *pEntity = CreateEntityByName( pszClassname );
		if ( pEntity )
		{
			CBaseAnimating *pAnimating = pEntity->GetBaseAnimating();
			if ( pAnimating )
			{
				pAnimating->SetOwnerEntity( pOwner );
				pAnimating->SetAbsOrigin( pOwner->GetAbsOrigin() );
				pAnimating->SetAbsAngles( pOwner->GetAbsAngles() );
				DispatchSpawn( pAnimating );

				QAngle angAngles;
				Vector vecOrigin;
				if ( GenerateWeaponTracedBoneMergePosition( pAnimating, vecOrigin, angAngles, pOwner ) )
				{
					if ( pAnimating->VPhysicsGetObject() )
					{
						pAnimating->VPhysicsGetObject()->SetPosition( vecOrigin, angAngles, true );
					}
					else
					{
						pAnimating->SetAbsOrigin( vecOrigin );
						pAnimating->SetAbsAngles( angAngles );
					}
				}
				else
				{
					UTIL_RemoveImmediate( pAnimating );
					pAnimating = NULL;
				}
				return pAnimating;
			}
			UTIL_RemoveImmediate( pEntity );
		}
	}
	return NULL;
#line 690
}
#endif // !CLIENT_DLL

void ParseVector( KeyValues *pKV, const char *pszKey, Vector &vec )
{
	vec.z = 0.0f; vec.y = 0.0f; vec.x = 0.0f;

	if ( !pKV || !pszKey )
		return;

	const char *pszValue = pKV->GetString( pszKey, "0 0 0" );
	if ( !pszValue || !*pszValue )
		return;

	float x = 0, y = 0, z = 0;
	if ( sscanf( pszValue, "%f %f %f", &x, &y, &z ) == 3 )
	{
		vec.x = x;
		vec.y = y;
		vec.z = z;
	}
}

#line 702
CTraceFilterCollisionGrenades::CTraceFilterCollisionGrenades( const IHandleEntity *passentity, const IHandleEntity *passentity2 )
	: m_pPassEnt( passentity ), m_pPassEnt2( passentity2 )
{
}
#line 707
