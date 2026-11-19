//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Brush volume that selects a fog controller and color correction
//
//=============================================================================//

#ifndef FOG_VOLUME_H
#define FOG_VOLUME_H
#ifdef _WIN32
#pragma once
#endif

class CFogController;
class CColorCorrection;

class CFogVolume : public CServerOnlyEntity
{
public:
	DECLARE_CLASS( CFogVolume, CServerOnlyEntity );
	DECLARE_DATADESC();

	CFogVolume();
	virtual ~CFogVolume();
	virtual void Spawn( void );
	virtual void Activate();

	static CFogVolume *FindFogVolumeForPosition_AndUpdateCC( const Vector &position );

	CFogController *GetFogController( void ) const { return m_hFogController.Get(); }
	CColorCorrection *GetColorCorrectionController( void ) const { return m_hColorCorrectionController.Get(); }

	void InputEnable( inputdata_t &data );
	void InputDisable( inputdata_t &data );

private:
	string_t m_fogName;
	string_t m_colorCorrectionName;

	CHandle< CFogController > m_hFogController;
	CHandle< CColorCorrection > m_hColorCorrectionController;

	bool m_bDisabled;
	bool m_bInFogVolumesList;

	void AddToGlobalList();
	void RemoveFromGlobalList();
};

extern CUtlVector< CFogVolume * > TheFogVolumes;

#endif // FOG_VOLUME_H
