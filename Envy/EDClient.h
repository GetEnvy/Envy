//
// EDClient.h
//
// This file is part of Envy (getenvy.com) � 2016-2018
// Portions copyright Shareaza 2002-2006 and PeerProject 2008-2014
//
// Envy is free software. You may redistribute and/or modify it
// under the terms of the GNU Affero General Public License
// as published by the Free Software Foundation (fsf.org);
// version 3 or later at your option. (AGPLv3)
//
// Envy is distributed in the hope that it will be useful,
// but AS-IS WITHOUT ANY WARRANTY; without even implied warranty
// of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU Affero General Public License 3.0 for details:
// (http://www.gnu.org/licenses/agpl.html)
//

#pragma once

#include "Transfer.h"
#include "HostBrowser.h"
#include "RC4.h"
#include "CryptoProvider.h"
#include "AICHManager.h"
#include "Ed2kLowIdCallback.h"

class CEDPacket;
class CDownload;
class CDownloadSource;
class CDownloadTransferED2K;
class CUploadTransferED2K;


class CEDClient : public CTransfer
{
public:
	CEDClient();
protected:
	virtual ~CEDClient();

public:
	CEDClient*	m_pEdPrev;
	CEDClient*	m_pEdNext;

// ClientID/Version
	Hashes::Guid m_oGUID;
	SOCKADDR_IN	m_pServer;
	DWORD		m_nClientID;
	WORD		m_nUDP;

	CString		m_sNick;
	BOOL		m_bEmule;
	DWORD		m_nVersion;
	DWORD		m_nEmVersion;
	DWORD		m_nEmCompatible;
	DWORD		m_nSoftwareVersion;

	// SecureID authentication (RSA SecureIdent not implemented — see SecureIdentPolicy.h / #75)
	BYTE		m_nSecureIdent[6];		// Reserved challenge/response buffer for future RSA SecureIdent
	DWORD		m_nSecureIdentState;	// ED2K_SECUREIDENT_STATE_*; verified only after real RSA

	// CryptLayer support
	BOOL		m_bCryptLayerActive;	// CryptLayer encryption is active
	BOOL		m_bCryptLayerRequested;	// CryptLayer handshake requested
	BOOL		m_bCryptLayerInitiator;	// TRUE if we initiated the handshake
	DWORD		m_nCryptLayerState;		// CryptLayer state (0=none, 2=negotiating, 3=active)
	BYTE*		m_pPeerPublicKey;		// Peer's RSA public key
	DWORD		m_nPeerKeyLen;			// Peer's public key length
	BYTE		m_RC4SendKey[16];		// RC4 send key
	BYTE		m_RC4RecvKey[16];		// RC4 receive key
	CRC4		m_RC4Send;				// RC4 send context
	CRC4		m_RC4Recv;				// RC4 receive context
	CCryptoProvider m_Crypto;			// Crypto provider for RSA operations

// Client capabilities 1
	BOOL		m_bEmAICH;					// Not supported
	BOOL		m_bEmUnicode;
	BOOL		m_bEmUDPVersion;
	BOOL		m_bEmDeflate;
	BOOL		m_bEmSecureID;				// Peer FeatureVersions SecureIdent nibble (local advertise is 0)
	BOOL		m_bEmSources;
	BOOL		m_bEmRequest;
	BOOL		m_bEmComments;
	BOOL		m_bEmPeerCache;				// Not supported
	BOOL		m_bEmBrowse;				// Browse support
	BOOL		m_bEmMultiPacket;			// Not supported
	BOOL		m_bEmPreview;				// Preview support

// Client capabilities 2
	BOOL		m_bEmSupportsCaptcha;
	BOOL		m_bEmSupportsSourceEx2;		// Source Exchange v2 support
	BOOL		m_bEmRequiresCryptLayer;	// Peer Hello: TCP obfuscation REQUIRE (#121)
	BOOL		m_bEmRequestsCryptLayer;	// Peer Hello: TCP obfuscation REQUEST
	BOOL		m_bEmSupportsCryptLayer;	// Peer Hello: TCP obfuscation SUPPORT
	BOOL		m_bEmExtMultiPacket;		// Not supported
	BOOL		m_bEmLargeFile;				// Large file support
	BOOL		m_nEmKadVersion;			// Not supported

// Other
	CDownloadTransferED2K*	m_pDownloadTransfer;
	CUploadTransferED2K*	m_pUploadTransfer;
	Hashes::Ed2kHash		m_oUpED2K;
	bool		m_bCallbackRequested;
	BOOL		m_bSeeking;
	BOOL		m_bLogin;
	QWORD		m_nUpSize;
	DWORD		m_nRunExCookie;
	DWORD		m_nDirsWaiting;

	// #87 phase-1: PUBLICIP query + C2C CALLBACK consume guard (not Buddy stack)
	Ed2kPublicIpQueryState m_oPublicIpQuery;
	Ed2kC2cCallbackConsumeGuard m_oC2cCallbackGuard;
	DWORD m_nObservedPublicIp; // last accepted PUBLICIP_ANSWER (0 = none); not a global identity claim alone

	// Dedicated Kad UDP firewall-test client (eMule KS_QUEUED_FWCHECK_UDP ->
	// KS_CONNECTING_FWCHECK_UDP -> KS_FWCHECK_UDP). CEDClients::OnRun creates it for
	// a contact the NODEFWCHECKUDP lookup picked; it dials, and once the Hello
	// exchange is done sends one OP_FWCHECKUDPREQ (m_bUdpFwCheckRequested).
	BOOL m_bUdpFwCheckClient;
	BOOL m_bUdpFwCheckRequested;
	DWORD m_nUdpFwCheckRound; // tester round captured at dial; stale closes must match
	WORD m_nKadUDP;           // Kad UDP port from the Hello UDPPORTS tag (high word), 0 = none

	BOOL		m_bOpenChat;
	BOOL		m_bCommentSent;

public:
	BOOL	ConnectTo(DWORD nClientID, WORD nClientPort, IN_ADDR* pServerAddress, WORD nServerPort, const Hashes::Guid& oGUID);
	BOOL	Equals(CEDClient* pClient);
	BOOL	Connect();
	void	Remove();
	void	Merge(CEDClient* pClient);
	void	CopyCapabilities(CEDClient* pClient);
	void	Send(CPacket* pPacket, BOOL bRelease = TRUE);
	void	OnRunEx(DWORD tNow);

	BOOL	AttachDownload(CDownloadTransferED2K* pDownload);
	void	OnDownloadClose();
	void	OnUploadClose();
	CString	GetSourceURL();
	void	WritePartStatus(CEDPacket* pPacket, CDownload* pDownload);
	BOOL	SeekNewDownload(CDownloadSource* pExcept = NULL);
	BOOL	SendCommentsPacket(int nRating, LPCTSTR pszComments);
	void	SendPreviewRequest(CDownload* pDownload);
	inline  void OpenChat() { m_bOpenChat = TRUE; }

protected:
	void	DetermineUserAgent();
	void	DetachDownload();
	void	DetachUpload();
	void	NotifyDropped();
	BOOL	OnLoggedIn();
	void SendUdpFirewallCheckRequest();
	void CancelUdpFirewallCheckClient();

	CHostBrowser*	GetBrowser() const;
	CDownloadSource* GetSource() const;			// Get download transfer source

public:
	virtual void	AttachTo(CConnection* pConnection);
	virtual void	Close(UINT nError = 0);

protected:
	virtual BOOL	OnRun();
	virtual BOOL	OnConnected();
	virtual void	OnDropped();
	virtual BOOL	OnWrite();
	virtual BOOL	OnRead();

protected:
	// CryptLayer methods
	void	InitCryptLayer();
	BOOL	StartCryptLayerHandshake();
	BOOL	ProcessCryptLayerHandshake(CEDPacket* pPacket);
	BOOL	OnCryptLayerPublicKey(CEDPacket* pPacket);
	BOOL	SendCryptLayerAnswer();
	BOOL	OnCryptLayerAnswer(CEDPacket* pPacket);
	BOOL	EncryptPacket(BYTE* pData, DWORD nLength);
	BOOL	DecryptPacket(BYTE* pData, DWORD nLength);
	BOOL	ShouldInitiateCryptLayer() const;

	// SecureID methods
	void	GenerateSecureIdent();
	void	GenerateSecureIdentResponse();
	BOOL	SendSecureIdentChallenge();
	BOOL	ProcessSecureIdentChallenge(CEDPacket* pPacket);
	BOOL	SendSecureIdentResponse();
	BOOL	ProcessSecureIdentResponse(CEDPacket* pPacket);
	BOOL	VerifySecureIdentResponse(const BYTE* response) const;
	BOOL	VerifySecureIdent() const;

protected:
	BOOL	OnPacket(CEDPacket* pPacket);
	void	SendHello(BYTE nType);
	BOOL	OnHello(CEDPacket* pPacket);
	void	SendEmuleInfo(BYTE nType);
	BOOL	OnEmuleInfo(CEDPacket* pPacket);
	BOOL	OnFileRequest(CEDPacket* pPacket);
	BOOL	OnFileStatusRequest(CEDPacket* pPacket);
	BOOL	OnHashsetRequest(CEDPacket* pPacket);
	BOOL	OnHashsetRequest2(CEDPacket* pPacket);
	BOOL	OnQueueRequest(CEDPacket* pPacket);
	BOOL	OnMultiPacketExt2(CEDPacket* pPacket);
	BOOL	OnMultiPacketAnswerExt2(CEDPacket* pPacket);
	BOOL	OnSourceRequest(CEDPacket* pPacket);
	BOOL	OnSourceAnswer(CEDPacket* pPacket);
	BOOL	OnSourceRequest2(CEDPacket* pPacket);
	BOOL	OnSourceAnswer2(CEDPacket* pPacket);
	BOOL	OnRequestPreview(CEDPacket* pPacket);
	BOOL	OnPreviewAnswer(CEDPacket* pPacket);
	// #87 LowID / PUBLICIP / C2C CALLBACK baseline (Buddy paths remain phase 2)
	void SendPublicIpRequest();
	BOOL OnPublicIpRequest(CEDPacket* pPacket);
	BOOL OnPublicIpAnswer(CEDPacket* pPacket);
	BOOL OnC2cCallback(CEDPacket* pPacket);
	BOOL OnReaskCallbackTcp(CEDPacket* pPacket);
	// Chat:
	BOOL	OnChatMessage(CEDPacket* pPacket);
	BOOL	OnCaptchaRequest(CEDPacket* pPacket);
	BOOL	OnCaptchaResult(CEDPacket* pPacket);
// Browse us:
	BOOL	OnAskSharedDirs(CEDPacket* pPacket);
	BOOL	OnViewSharedDir(CEDPacket* pPacket);
// Browse remote host:
	BOOL	OnAskSharedDirsAnswer(CEDPacket* pPacket);
	BOOL	OnViewSharedDirAnswer(CEDPacket* pPacket);
	BOOL	OnAskSharedDirsDenied(CEDPacket* pPacket);

public:
	BOOL	OnUdpReask(CEDPacket* pPacket);
	BOOL	OnUdpReaskAck(CEDPacket* pPacket);
	BOOL	OnUdpQueueFull(CEDPacket* pPacket);
	BOOL	OnUdpFileNotFound(CEDPacket* pPacket);

	inline BOOL IsOnline() const { return m_bConnected && m_bLogin; }

	DWORD GetID() const;
};
