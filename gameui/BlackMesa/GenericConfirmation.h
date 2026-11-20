//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's confirmation box (from Portal 2's BaseModUI GenericConfirmation)
//
//=============================================================================//

#ifndef GENERICCONFIRMATION_H
#define GENERICCONFIRMATION_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"

class GenericConfirmation : public CBlackMesaBaseFrame
{
	DECLARE_CLASS_SIMPLE( GenericConfirmation, CBlackMesaBaseFrame );

public:
	GenericConfirmation( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~GenericConfirmation();

	typedef void (*Callback_t)(void);

	struct Data_t
	{
		Data_t() :
			pWindowTitle( NULL ),
			pMessageText( NULL ),
			bOkButtonEnabled( false ),
			bCancelButtonEnabled( false ),
			pfnOkCallback( NULL ),
			pfnCancelCallback( NULL )
		{
		}

		const char		*pWindowTitle;
		const char		*pMessageText;
		bool			bOkButtonEnabled;
		bool			bCancelButtonEnabled;
		Callback_t		pfnOkCallback;
		Callback_t		pfnCancelCallback;
	};

	void SetUsageData( const Data_t &data );
	const Data_t &GetUsageData() const { return m_data; }

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void OnCommand( const char *command );
	virtual void OnOpen();
	virtual void LoadLayout();
	virtual void PaintBackground();

private:
	Data_t			m_data;
	bool			m_bNeedsMoveToFront;
	vgui::Label		*m_pLblMessage;
	int				m_nMinWide;
	int				m_nMinTall;
};

#endif // GENERICCONFIRMATION_H
