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

class IConfirmationCallback
{
public:
	virtual void OnConfirm() = 0;
	virtual void OnCancel() = 0;
};

class HybridButtonListener
{
public:
	virtual void OnHybridButtonPressed( HybridButton *pButton ) = 0;
};

template < class T > class IEventHandler;

template < class T >
class IEventDispatcher
{
public:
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

	template < typename F >
	void Dispatch( F fn )
	{
		int nCount = m_Handlers.Count();
		for ( int i = 0; i < nCount; i++ )
		{
			T *pTarget = m_Handlers[i]->m_pTarget;
			if ( pTarget )
			{
				std::function< void() > callback = std::bind( fn, pTarget );
				callback();
			}
		}
	}

	template < typename F, typename A >
	void Dispatch( F fn, A arg )
	{
		int nCount = m_Handlers.Count();
		for ( int i = 0; i < nCount; i++ )
		{
			T *pTarget = m_Handlers[i]->m_pTarget;
			if ( pTarget )
			{
				std::function< void() > callback = std::bind( fn, pTarget, arg );
				callback();
			}
		}
	}

	CUtlVector< IEventHandler< T > * > m_Handlers;
};

template < class T >
class IEventHandler
{
public:
	IEventHandler() : m_pTarget( NULL ) {}

	virtual ~IEventHandler()
	{
		RemoveAllDispatchers();
	}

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
