//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Typed callbacks between GameUI2 panels: a dispatcher calls a member function of
//			every handler's target through std::bind
//
//===========================================================================//

#ifndef EVENTDISPATCHER_H
#define EVENTDISPATCHER_H
#pragma once

#include <functional>
#include "tier1/utlvector.h"

class HybridButton;

struct IConfirmationCallback
{
	virtual void OnConfirm() = 0;
	virtual void OnCancel() = 0;
};

struct HybridButtonListener
{
	virtual void OnHybridButtonPressed( HybridButton *pButton ) = 0;
};

template < class T > struct IEventHandler;

template < class T >
struct IEventDispatcher
{
	virtual ~IEventDispatcher()
	{
		RemoveAllHandlers();
	}

	void AddHandler( IEventHandler< T > *pHandler )
	{
		m_Handlers.AddToTail( pHandler );
	}

	void RemoveHandler( IEventHandler< T > *pHandler )
	{
		m_Handlers.FindAndFastRemove( pHandler );
	}

	void RemoveAllHandlers()
	{
		int nCount = m_Handlers.Count();
		for ( int i = 0; i < nCount; i++ )
		{
			m_Handlers[i]->m_Dispatchers.FindAndRemove( this );
		}
		m_Handlers.RemoveAll();
	}

	template < typename... Args >
	void Dispatch( void ( T::*fn )( Args... ), Args... args )
	{
		int nCount = m_Handlers.Count();
		for ( int i = 0; i < nCount; i++ )
		{
			IEventHandler< T > *pHandler = m_Handlers[i];
			if ( pHandler->GetTarget() )
			{
				std::function< void( Args... ) > callback = std::bind( fn, pHandler->GetTarget(), args... );
				callback( args... );
			}
		}
	}

	CUtlVector< IEventHandler< T > * > m_Handlers;
};

template < class T >
struct IEventHandler
{
	IEventHandler() : m_pTarget( NULL ) {}

	T *GetTarget() const { return m_pTarget; }

	virtual ~IEventHandler()
	{
		RemoveAllDispatchers();
	}

	T *GetTarget() const { return m_pTarget; }

	void RemoveAllDispatchers()
	{
		int nCount = m_Dispatchers.Count();
		for ( int i = 0; i < nCount; i++ )
		{
			m_Dispatchers[i]->m_Handlers.FindAndFastRemove( this );
		}
		m_Dispatchers.RemoveAll();
	}

	CUtlVector< IEventDispatcher< T > * > m_Dispatchers;
	T *m_pTarget;
};

#endif // EVENTDISPATCHER_H
