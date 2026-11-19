//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Tau cannon beam: temp entity plus the server-side beam simulation
//			(damage, reflection off shallow surfaces, wall penetration).
//
//=============================================================================//

#ifndef TE_TAU_BEAM_H
#define TE_TAU_BEAM_H
#ifdef _WIN32
#pragma once
#endif

class CBaseCombatWeapon;

#ifndef CLIENT_DLL
void TE_TauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge );
#endif

class CTauBeam
{
public:
	CTauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge, CBaseCombatWeapon *pWeapon );

	void			EmitBeam( void );
	void			ProgressBeam( trace_t &tr, const Vector &vecDir, float flCharge, bool bInitialBeam, bool bSplitBeam );
	bool			ShouldReflect( const trace_t &tr, const Vector &vecDir, float flCharge );
	bool			ShouldPenetrate( const trace_t &tr, const Vector &vecDir, float flCharge, bool bUnused );
	void			ApplyDamage( trace_t &tr, const Vector &vecDir, float flCharge );
	void			ApplyRadiusDamage( const Vector &vecOrigin, const Vector &vecDir, float flCharge );
#ifdef CLIENT_DLL
	void			DrawBeam( const trace_t &tr, const Vector &vecDir, float flCharge, bool bInitialBeam, bool bSplitBeam );
	void			DrawImpact( const Vector &vecOrigin, const Vector &vecNormal, float flCharge );
#endif

private:
	CBasePlayer			*m_pPlayer;
	CBaseCombatWeapon	*m_pWeapon;
	float				m_flCharge;
	Vector				m_vecOrigin;
	QAngle				m_angAngles;
};

#endif // TE_TAU_BEAM_H
