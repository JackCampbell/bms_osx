//========= Copyright Valve Corporation, All rights reserved. ============//
//
//=======================================================================================//

#ifndef SV_FTP_H
#define SV_FTP_H
#ifdef _WIN32
#pragma once
#endif

//----------------------------------------------------------------------------------------

#include "platform.h"
#include "qlimits.h"
#include "spew.h"

//----------------------------------------------------------------------------------------

class CBasePublishJob;

//----------------------------------------------------------------------------------------

//
// Callbacks a CFtp uses to customize a curl FTP session.
//
class IFtp
{
public:
	virtual bool		FTP_IsCurlResultOK( int nResult ) const = 0;
	virtual const char	*FTP_GetFilename() const = 0;
	virtual bool		FTP_SetupAdditionalCurlOperations( void *pCurl ) = 0;
	virtual void		FTP_OnPreExecuteCurlOperations() = 0;
	virtual void		FTP_OnPostExecuteCurlOperations() = 0;
	virtual void		FTP_SetError( int nError, const char *pError ) = 0;
};

//----------------------------------------------------------------------------------------

class CFtp : public IFtp,
			 public CBaseSpewer
{
public:
	CFtp( const char *pHostname, const char *pRemotePath, const char *pLogin, const char *pPassword,
		  int nPort, IFtp *pFtp, ISpewer *pSpewer = g_pDefaultSpewer );
	virtual ~CFtp() {}

	enum FtpError_t
	{
		ERROR_CURL_INIT_FAILED = 1000,
		ERROR_LOCAL_FILE,
	};

	void				UseProxy( const char *pProxyHost, int nProxyPort );
	bool				Go();

	static size_t		ReadCallback( void *pPtr, size_t nSize, size_t nMemb, void *pStream );

	//
	// IFtp - forwards to the IFtp passed to the constructor, if any
	//
	virtual bool		FTP_IsCurlResultOK( int nResult ) const;
	virtual const char	*FTP_GetFilename() const;
	virtual bool		FTP_SetupAdditionalCurlOperations( void *pCurl );
	virtual void		FTP_OnPreExecuteCurlOperations();
	virtual void		FTP_OnPostExecuteCurlOperations();
	virtual void		FTP_SetError( int nError, const char *pError );

private:
	char				m_szHostname[MAX_OSPATH];
	char				m_szRemotePath[MAX_OSPATH];
	char				m_szLogin[MAX_OSPATH];
	char				m_szPassword[MAX_OSPATH];
	int					m_nPort;
	bool				m_bUseProxy;
	int					m_nProxyPort;
	char				m_szProxyHost[MAX_OSPATH];
	IFtp				*m_pFtp;
};

//----------------------------------------------------------------------------------------

CBasePublishJob *SV_CreateFtpUploadJob( const char *pLocalFilename );

//----------------------------------------------------------------------------------------

#endif // SV_FTP_H
