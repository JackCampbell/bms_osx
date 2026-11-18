//========= Copyright Valve Corporation, All rights reserved. ============//
//
//=======================================================================================//

#include "sv_ftp.h"
#include "sv_filepublish.h"
#include "sv_replaycontext.h"
#include "replay_dbg.h"
#include "fmtstr.h"
#include "filesystem.h"
#include "curl/curl.h"
#include <errno.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//----------------------------------------------------------------------------------------

ConVar replay_publish_simulate_delay_ftp( "replay_publish_simulate_delay_ftp", "0", FCVAR_DONTRECORD,
	"Simulate a delay (in seconds) when publishing replay data via FTP.", true, 0.0f, true, 60.0f );

//----------------------------------------------------------------------------------------

CFtp::CFtp( const char *pHostname, const char *pRemotePath, const char *pLogin, const char *pPassword,
			int nPort, IFtp *pFtp, ISpewer *pSpewer/*=g_pDefaultSpewer*/ )
:	CBaseSpewer( pSpewer ),
	m_bUseProxy( false ),
	m_nProxyPort( 0 )
{
	V_strncpy( m_szHostname, pHostname, sizeof( m_szHostname ) );
	V_strncpy( m_szRemotePath, pRemotePath, sizeof( m_szRemotePath ) );
	V_strncpy( m_szLogin, pLogin, sizeof( m_szLogin ) );
	V_strncpy( m_szPassword, pPassword, sizeof( m_szPassword ) );

	m_szProxyHost[0] = '\0';
	m_nPort = nPort;
	m_pFtp = pFtp;
}

void CFtp::UseProxy( const char *pProxyHost, int nProxyPort )
{
	m_bUseProxy = true;
	V_strncpy( m_szProxyHost, pProxyHost, sizeof( m_szProxyHost ) );
	m_nProxyPort = nProxyPort;
}

size_t CFtp::ReadCallback( void *pPtr, size_t nSize, size_t nMemb, void *pStream )
{
	return fread( pPtr, nSize, nMemb, (FILE *)pStream );
}

bool CFtp::Go()
{
	PrintEventStartMsg( "Initializing FTP" );

	CURL *pCurl = curl_easy_init();
	if ( !pCurl )
	{
		PrintEventResult( false );
		FTP_SetError( ERROR_CURL_INIT_FAILED, "Curl init failed" );
		return false;
	}
	PrintEventResult( true );

	// Build the URL and login string
	const char *pFilename = FTP_GetFilename();
	const char *pSeparator = V_strlen( m_szRemotePath ) == 1 ? "" : "/";
	CFmtStr fmtURL( "ftp://%s:%i%s%s%s", m_szHostname, m_nPort, m_szRemotePath, pSeparator, pFilename );
	CFmtStr fmtLogin( "%s:%s", m_szLogin, m_szPassword );

	curl_easy_setopt( pCurl, CURLOPT_URL, fmtURL.Access() );
	curl_easy_setopt( pCurl, CURLOPT_USERPWD, fmtLogin.Access() );

	if ( m_bUseProxy )
	{
		CFmtStr fmtProxy( "%s:%i", m_szProxyHost, m_nProxyPort );
		curl_easy_setopt( pCurl, CURLOPT_PROXY, fmtProxy.Access() );
	}

	if ( !FTP_SetupAdditionalCurlOperations( pCurl ) )
		return false;

	FTP_OnPreExecuteCurlOperations();

	const CURLcode nResult = curl_easy_perform( pCurl );
	curl_easy_cleanup( pCurl );

	FTP_OnPostExecuteCurlOperations();

	if ( !FTP_IsCurlResultOK( nResult ) )
	{
		PrintEventResult( false );
		FTP_SetError( nResult, curl_easy_strerror( nResult ) );
		return false;
	}

	IF_REPLAY_DBG( Warning( "FTP operation succeeded for: %s\n", fmtURL.Access() ) );
	PrintEventResult( true );

	return true;
}

bool CFtp::FTP_IsCurlResultOK( int nResult ) const
{
	if ( m_pFtp )
		return m_pFtp->FTP_IsCurlResultOK( nResult );

	return nResult == CURLE_OK;
}

const char *CFtp::FTP_GetFilename() const
{
	if ( m_pFtp )
		return m_pFtp->FTP_GetFilename();

	return "";
}

bool CFtp::FTP_SetupAdditionalCurlOperations( void *pCurl )
{
	if ( m_pFtp )
		return m_pFtp->FTP_SetupAdditionalCurlOperations( pCurl );

	return true;
}

void CFtp::FTP_OnPreExecuteCurlOperations()
{
	if ( m_pFtp )
	{
		m_pFtp->FTP_OnPreExecuteCurlOperations();
	}
}

void CFtp::FTP_OnPostExecuteCurlOperations()
{
	if ( m_pFtp )
	{
		m_pFtp->FTP_OnPostExecuteCurlOperations();
	}
}

void CFtp::FTP_SetError( int nError, const char *pError )
{
	if ( m_pFtp )
	{
		m_pFtp->FTP_SetError( nError, pError );
	}
}

//----------------------------------------------------------------------------------------

class CFtpUploadJob : public CBasePublishJob,
					  public IFtp
{
public:
	CFtpUploadJob( const char *pLocalFilename, const char *pHostname, const char *pRemotePath,
				   const char *pLogin, const char *pPassword, int nPort, const char *pProxyHost,
				   int nProxyPort );

private:
	virtual JobStatus_t	DoExecute();
	virtual void		DoCleanup();

	//
	// IFtp
	//
	virtual const char	*FTP_GetFilename() const;
	virtual bool		FTP_IsCurlResultOK( int nResult ) const;
	virtual bool		FTP_SetupAdditionalCurlOperations( void *pCurl );
	virtual void		FTP_OnPreExecuteCurlOperations();
	virtual void		FTP_OnPostExecuteCurlOperations();
	virtual void		FTP_SetError( int nError, const char *pError );

	FILE				*m_pFile;
	char				m_szLocalFilename[MAX_OSPATH];
	CFtp				*m_pFtp;
};

CFtpUploadJob::CFtpUploadJob( const char *pLocalFilename, const char *pHostname, const char *pRemotePath,
							  const char *pLogin, const char *pPassword, int nPort, const char *pProxyHost,
							  int nProxyPort )
:	m_pFile( NULL )
{
	SetFlags( GetFlags() | JF_IO );

	V_strcpy( m_szLocalFilename, pLocalFilename );

	m_pFtp = new CFtp( pHostname, pRemotePath, pLogin, pPassword, nPort, this );

	if ( pProxyHost )
	{
		m_pFtp->UseProxy( pProxyHost, nProxyPort );
	}
}

JobStatus_t CFtpUploadJob::DoExecute()
{
	SimulateDelay( replay_publish_simulate_delay_ftp.GetInt(), "FTP" );

	return m_pFtp->Go() ? JOB_OK : JOB_FAILED;
}

void CFtpUploadJob::DoCleanup()
{
	delete m_pFtp;
	m_pFtp = NULL;
}

const char *CFtpUploadJob::FTP_GetFilename() const
{
	return V_UnqualifiedFileName( m_szLocalFilename );
}

bool CFtpUploadJob::FTP_IsCurlResultOK( int nResult ) const
{
	return nResult == CURLE_OK;
}

bool CFtpUploadJob::FTP_SetupAdditionalCurlOperations( void *pCurl )
{
	PrintEventStartMsg( "Getting file size" );
	const curl_off_t nFileSize = g_pFullFileSystem->Size( m_szLocalFilename );
	if ( !nFileSize )
	{
		PrintEventResult( false );
		CFmtStr fmtError( "Failed to get file size for file '%s'\n", m_szLocalFilename );
		SetError( CFtp::ERROR_LOCAL_FILE, fmtError.Access() );
		return false;
	}
	PrintEventResult( true );

	PrintEventStartMsg( "Opening local file for read" );
	m_pFile = fopen( m_szLocalFilename, "rb" );
	if ( !m_pFile )
	{
		PrintEventResult( false );
		CFmtStr fmtError( "Failed to open input file '%s': %s\n", m_szLocalFilename, strerror( errno ) );
		SetError( CFtp::ERROR_LOCAL_FILE, fmtError.Access() );
		return false;
	}
	PrintEventResult( true );

	curl_easy_setopt( pCurl, CURLOPT_READFUNCTION, CFtp::ReadCallback );
	curl_easy_setopt( pCurl, CURLOPT_UPLOAD, 1L );
	curl_easy_setopt( pCurl, CURLOPT_READDATA, m_pFile );
	curl_easy_setopt( pCurl, CURLOPT_INFILESIZE_LARGE, nFileSize );

	return true;
}

void CFtpUploadJob::FTP_OnPreExecuteCurlOperations()
{
	PrintEventStartMsg( "Logging in and uploading" );
}

void CFtpUploadJob::FTP_OnPostExecuteCurlOperations()
{
	if ( fclose( m_pFile ) )
	{
		CFmtStr fmtError( "Failed to close file: %s", strerror( errno ) );
		PrintEventError( fmtError.Access() );
	}
}

void CFtpUploadJob::FTP_SetError( int nError, const char *pError )
{
	SetError( nError, pError );
}

//----------------------------------------------------------------------------------------

CBasePublishJob *SV_CreateFtpUploadJob( const char *pLocalFilename )
{
	extern ConVar replay_fileserver_offload_remotepath;
	extern ConVar replay_fileserver_offload_login;
	extern ConVar replay_fileserver_offload_password;
	extern ConVar replay_fileserver_offload_port;
	extern ConVar replay_fileserver_offload_useproxy;
	extern ConVar replay_fileserver_offload_proxy_port;

	const char *pHostname = SV_GetFileserverIP();
	const char *pRemotePath = replay_fileserver_offload_remotepath.GetString();
	const char *pLogin = replay_fileserver_offload_login.GetString();
	const char *pPassword = replay_fileserver_offload_password.GetString();
	const int nPort = replay_fileserver_offload_port.GetInt();
	const char *pProxyHost = replay_fileserver_offload_useproxy.GetBool() ? SV_GetFileserverProxyIP() : NULL;
	const int nProxyPort = replay_fileserver_offload_proxy_port.GetInt();

	return new CFtpUploadJob( pLocalFilename, pHostname, pRemotePath, pLogin, pPassword, nPort, pProxyHost, nProxyPort );
}

//----------------------------------------------------------------------------------------
