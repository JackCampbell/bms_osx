//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: JSON messages between the client and the external UI.
//
//=============================================================================//

#include "tier0/platform.h"
#include "tier1/strtools.h"
#include "tier1/utlvector.h"
#include "bms_proxyui.h"
#include "KeyValues.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef _MSC_VER
static bool AddJSONObject( KeyValues *pParent, const rapidjson::Value &value, int nDepth );
#endif

static bool AddJSONValue( KeyValues *pParent, const char *pszName, const rapidjson::Value &value, int nDepth )
{
	switch ( value.GetType() )
	{
	case rapidjson::kObjectType:
#ifdef _MSC_VER
		return nDepth < 32 && AddJSONObject( pParent->FindKey( pszName, true ), value, nDepth + 1 );
#else
	{
		if ( nDepth >= 32 )
			return false;

		int nChildDepth = nDepth + 1;
		KeyValues *pKey = pParent->FindKey( pszName, true );
		for ( rapidjson::Value::ConstMemberIterator it = value.MemberBegin(); it != value.MemberEnd(); ++it )
		{
			if ( !AddJSONValue( pKey, it->name.GetString(), it->value, nChildDepth ) )
				return false;
		}
		return true;
	}
#endif

	case rapidjson::kArrayType:
	{
		if ( nDepth >= 32 )
			return false;

		KeyValues *pKey = pParent->FindKey( pszName, true );
		for ( rapidjson::SizeType i = 0; i < value.Size(); ++i )
		{
			char szIndex[16];
			V_snprintf( szIndex, sizeof( szIndex ), "%u", i );
			if ( !AddJSONValue( pKey, szIndex, value[i], nDepth + 1 ) )
				return false;
		}
		return true;
	}

	case rapidjson::kStringType:
		pParent->SetString( pszName, value.GetString() );
		return true;

	case rapidjson::kTrueType:
		pParent->SetInt( pszName, 1 );
		return true;

	case rapidjson::kFalseType:
		pParent->SetInt( pszName, 0 );
		return true;

	case rapidjson::kNumberType:
		if ( value.IsInt() )
			pParent->SetInt( pszName, value.GetInt() );
		else
			pParent->SetFloat( pszName, value.GetFloat() );
		return true;

	default:
		return true;
	}
}

struct ProxyUIMessage::Impl
{
	Impl() : m_Writer( m_Buffer ) {}

	rapidjson::StringBuffer m_Buffer;
	rapidjson::Writer< rapidjson::StringBuffer > m_Writer;
	CUtlVector< bool > m_Stack;		// true for arrays
};

ProxyUIMessage::~ProxyUIMessage()
{
	delete m_pImpl;
}

void ProxyUIMessage::EndObject()
{
	if ( m_pImpl->m_Stack.Count() > 1 )
	{
		m_pImpl->m_Writer.EndObject();
		m_pImpl->m_Stack.RemoveMultipleFromTail( 1 );
	}
}

void ProxyUIMessage::EndArray()
{
	if ( m_pImpl->m_Stack.Count() > 1 )
	{
		m_pImpl->m_Writer.EndArray();
		m_pImpl->m_Stack.RemoveMultipleFromTail( 1 );
	}
}

const char *ProxyUIMessage::GetString()
{
	while ( m_pImpl->m_Stack.Count() > 0 )
	{
		if ( m_pImpl->m_Stack.Tail() )
			m_pImpl->m_Writer.EndArray();
		else
			m_pImpl->m_Writer.EndObject();
		m_pImpl->m_Stack.RemoveMultipleFromTail( 1 );
	}
	return m_pImpl->m_Buffer.GetString();
}

void ProxyUIMessage::AddBool( const char *pszName, bool bValue )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );
	m_pImpl->m_Writer.Bool( bValue );
}

void ProxyUIMessage::AddInt( const char *pszName, int nValue )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );
	m_pImpl->m_Writer.Int( nValue );
}

void ProxyUIMessage::AddFloat( const char *pszName, float flValue )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );
	m_pImpl->m_Writer.Double( IsFinite( flValue ) ? flValue : 0.0f );
}

void ProxyUIMessage::BeginArray( const char *pszName )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );
	m_pImpl->m_Writer.StartArray();
	m_pImpl->m_Stack.AddToTail( true );
}

void ProxyUIMessage::BeginObject( const char *pszName )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );
	m_pImpl->m_Writer.StartObject();
	m_pImpl->m_Stack.AddToTail( false );
}

void ProxyUIMessage::AddString( const char *pszName, const char *pszValue )
{
	if ( pszName )
		m_pImpl->m_Writer.Key( pszName );

	if ( !pszValue )
		pszValue = "";

	if ( Q_UnicodeValidate( pszValue ) )
	{
		m_pImpl->m_Writer.String( pszValue );
		return;
	}

	CUtlVector< char > repaired;
	repaired.AddMultipleToTail( V_strlen( pszValue ) + 1, pszValue );
	Q_UnicodeRepair( repaired.Base() );
	m_pImpl->m_Writer.String( repaired.Base() );
}

ProxyUIMessage::ProxyUIMessage( const char *pszId )
{
	m_pImpl = new Impl;
	m_pImpl->m_Writer.StartObject();
	m_pImpl->m_Stack.AddToTail( false );
	AddString( "id", pszId );
}

#ifdef _MSC_VER
static bool AddJSONObject( KeyValues *pParent, const rapidjson::Value &value, int nDepth )
{
	for ( rapidjson::Value::ConstMemberIterator it = value.MemberBegin(); it != value.MemberEnd(); ++it )
	{
		if ( !AddJSONValue( pParent, it->name.GetString(), it->value, nDepth ) )
			return false;
	}
	return true;
}
#endif

KeyValues *ProxyUI_ParseMessage( const char *pszMessage )
{
	if ( !pszMessage )
		return NULL;

	rapidjson::Document document;
	document.Parse< rapidjson::kParseIterativeFlag >( pszMessage );
	if ( document.HasParseError() || !document.IsObject() )
		return NULL;

	KeyValues *pMessage = new KeyValues( "message" );
#ifdef _MSC_VER
	if ( !AddJSONObject( pMessage, document, 1 ) )
	{
		pMessage->deleteThis();
		return NULL;
	}
#else
	for ( rapidjson::Value::ConstMemberIterator it = document.MemberBegin(); it != document.MemberEnd(); ++it )
	{
		if ( !AddJSONValue( pMessage, it->name.GetString(), it->value, 1 ) )
		{
			pMessage->deleteThis();
			return NULL;
		}
	}
#endif
	return pMessage;
}
