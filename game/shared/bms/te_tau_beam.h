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

#ifndef CLIENT_DLL

class CBaseCombatWeapon;

void TE_TauBeam( int iPlayerIndex, const Vector &vecOrigin, const QAngle &angAngles, float flCharge );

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

private:
	CBasePlayer			*m_pPlayer;
	CBaseCombatWeapon	*m_pWeapon;
	float				m_flCharge;
	Vector				m_vecOrigin;
	QAngle				m_angAngles;
};

#endif // !CLIENT_DLL

#endif // TE_TAU_BEAM_H
