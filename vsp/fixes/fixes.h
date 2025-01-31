#ifndef _INCLUDE_FIXES_VSP_H_
#define _INCLUDE_FIXES_VSP_H_

#include "../includes/CDetour/detours.h"
#include "utlvector.h"

#define ENGINE_NAME SOURCE_BIN_PREFIX "engine" SOURCE_BIN_SUFFIX SOURCE_BIN_EXT

#define VSP_LOG_PREFIX "[STVS] "

#define PORT_RCON			27015	// Default RCON port, TCP
#define	PORT_MASTER			27011	// Default master port, UDP
#define PORT_CLIENT			27005	// Default client port, UDP/TCP
#define PORT_SERVER			27015	// Default server port, UDP/TCP
#define PORT_HLTV			27020	// Default hltv port

enum ESocketIndex_t
{
	NS_INVALID = -1,

	NS_CLIENT = 0,	// client socket
	NS_SERVER,	// server socket
	NS_HLTV,
};

typedef struct
{
	int			nPort;		// UDP/TCP use same port number
	bool		bListening;	// true if TCP port is listening
	int			hUDP;		// handle to UDP socket from socket()
	int			hTCP;		// handle to TCP socket from socket()
} netsocket_t;

class CRelayFix
{
public:
	bool CreateDetour(const char* pModuleName);
	void DestroyDetour();

	bool GetNetDedicated();
	void SetNetDedicated(bool bSetType);

	bool GetNetHLTV();
	void SetNetHLTV(bool bSetType);

	int GetSocketPort(int nSockIdx);

	bool IsRelayFeatureEnabled();

	void NET_CloseSocket(int hSocket, ESocketIndex_t nSockIdx, bool bSockIdxFnPass = false);

	int GetSocketUDP(int nSockIdx);

private:
	CDetour* m_pDetour_NetOpenSockets = NULL;

	bool* m_pNetDedicated = NULL;
	bool* m_pNetHLTV = NULL;

	CUtlVector<netsocket_t>* m_pNetSockets = NULL;

	uintptr_t m_pFnNetCloseSocket = uintptr_t(NULL);
};

extern CRelayFix g_RelayFix;

#endif // _INCLUDE_FIXES_VSP_H_
