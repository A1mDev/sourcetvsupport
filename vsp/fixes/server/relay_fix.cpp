#include "../fixes.h"
#include "util.h"
#include "gamedata.h"
#include "plugin_vsp.h"
#include "tier0/icommandline.h"

// @A1m`:
// We can't call this function via c++ in linux and hook it with 'detours',
// because the compiler has optimized the code and it also removed one unused parameter in linux.
// Now this function in Linux has 3 non-stack parameters located in registers eax ecx edx, and 2 stack parameters 
// (when called inside 'engine_srv', parameters are write in esp, esp + 4), 
// when called through c ++ we get a crash in Linux.
// Because of this, we use patching inside function 'NET_OpenSockets', see below (if the SourceTV relay function is enabled).

// Game code (IPPROTO_UDP 17)
#if 0
void NET_OpenSockets(void)
{
	// Xbox 360 uses VDP protocol to combine encrypted game data with clear voice data
	// 'nProtocol' param for windows only
	const int nProtocol = X360SecureNetwork() ? IPPROTO_VDP : IPPROTO_UDP;

	OpenSocketInternal(NS_SERVER, hostport.GetInt(), PORT_SERVER, "server", nProtocol, false);

	-if (!net_dedicated)
		- {
		OpenSocketInternal(NS_CLIENT, clientport.GetInt(), PORT_CLIENT, "client", nProtocol, true);
		-}

	if (net_hltv)
	{
		OpenSocketInternal(NS_HLTV, hltvport.GetInt(), PORT_HLTV, "hltv", nProtocol, false);
	}
}
#endif

DETOUR_DECL_STATIC0(Handler_NetOpenSockets, void)
{
	Msg("[Handler_NetOpenSockets] Trying to open a client socket""\n");

	bool bOldNetDedicated = g_RelayFix.GetNetDedicated();
	//bool bOldNetHLTV = g_RelayFix.GetNetDedicated();

	g_RelayFix.SetNetDedicated(false);
	//g_RelayFix.SetNetHLTV(true);

	DETOUR_STATIC_CALL(Handler_NetOpenSockets)(); // call real function

	Msg(VSP_LOG_PREFIX "Sockets open. Ports - client: %d, server: %d, hltv: %d. SourceTV relay enabled""\n", \
		g_RelayFix.GetSocketPort(NS_CLIENT), g_RelayFix.GetSocketPort(NS_SERVER), g_RelayFix.GetSocketPort(NS_HLTV));

	g_RelayFix.SetNetDedicated(bOldNetDedicated);
	//g_RelayFix.SetNetHLTV(bOldNetHLTV);

	/*int iServerUDPSocket = g_RelayFix.GetSocketUDP(NS_SERVER);
	if (iServerUDPSocket) {
		g_RelayFix.NET_CloseSocket(iServerUDPSocket, NS_SERVER);
	}

	int iServerSocketPort = g_RelayFix.GetSocketPort(NS_SERVER);
	if (iServerSocketPort > 1) {
		Msg(VSP_LOG_PREFIX "Failed to close server socket(port: %d). Please contact the author""\n", iServerSocketPort);

		//return;
	}*/

	if (g_RelayFix.GetSocketPort(NS_CLIENT) < 1) {
		Msg(VSP_LOG_PREFIX "Failed to open client socket. Please contact the author""\n");

		//return;
	}

	Msg(VSP_LOG_PREFIX "Sockets open post. Ports - client: %d, server: %d, hltv: %d. SourceTV relay enabled""\n", \
		g_RelayFix.GetSocketPort(NS_CLIENT), g_RelayFix.GetSocketPort(NS_SERVER), g_RelayFix.GetSocketPort(NS_HLTV));
}

bool CRelayFix::CreateDetour(const char* pModuleName)
{
	size_t iSigSize = 0;

	m_pNetDedicated = (bool*)UTIL_SignatureToAddress(pModuleName, SIG_BNETDEDICATED);
	if (m_pNetDedicated == NULL) {
		Msg(VSP_LOG_PREFIX "Failed to find signature '%s'. Please contact the author""\n", SIG_BNETDEDICATED_NAME);

		return false;
	}

	m_pNetSockets = reinterpret_cast<CUtlVector<netsocket_t>*>(UTIL_SignatureToAddress(pModuleName, SIG_UVECNETSOCKETS));
	if (m_pNetSockets == NULL) {
		Msg(VSP_LOG_PREFIX "Failed to find signature '%s'. Please contact the author""\n", SIG_UVECNETSOCKETS_NAME);

		return false;
	}

	m_pNetHLTV = (bool*)UTIL_SignatureToAddress(pModuleName, SIG_BNETHLTV);
	if (m_pNetHLTV == NULL) {
		Msg(VSP_LOG_PREFIX "Failed to find signature '%s'. Please contact the author""\n", SIG_BNETHLTV_NAME);

		return false;
	}

	m_pFnNetCloseSocket = UTIL_SignatureToAddress(pModuleName, SIG_NETCLOSOCKET, &iSigSize);
	if (m_pFnNetCloseSocket == (uintptr_t)(NULL)) {
		Msg(VSP_LOG_PREFIX "Failed to find signature '%s'. Please contact the author""\n", SIG_NETCLOSOCKET_NAME);

		return false;
	}

	Msg("Find m_pFnNetCloseSocket: %x""\n", m_pFnNetCloseSocket);

	const char* pFnName = SIG_NETOPENSOCKETS_NAME;

	uintptr_t NetOpenSockes_pfn = UTIL_SignatureToAddress(pModuleName, SIG_NETOPENSOCKETS, &iSigSize);
	if (NetOpenSockes_pfn == (uintptr_t)(NULL)) {
		Msg(VSP_LOG_PREFIX "Failed to find signature '%s'. Please contact the author""\n", pFnName);

		return false;
	}

	if (IsRelayFeatureEnabled()) {
		m_pDetour_NetOpenSockets = DETOUR_CREATE_STATIC(Handler_NetOpenSockets, (void*)NetOpenSockes_pfn);
		if (m_pDetour_NetOpenSockets == NULL) {
			Msg(VSP_LOG_PREFIX "Could not obtain signature for '%s'""\n", pFnName);

			return false;
		}

		m_pDetour_NetOpenSockets->EnableDetour();

		Msg(VSP_LOG_PREFIX "[%s] Enable detour. Detour ptr: %x, func ptr: %x, sig size: %d""\n", \
			pFnName, m_pDetour_NetOpenSockets, NetOpenSockes_pfn, iSigSize);
	}

	return true;
}

bool CRelayFix::GetNetDedicated()
{
	return *m_pNetDedicated;
}

void CRelayFix::SetNetDedicated(bool bSetType)
{
	*m_pNetDedicated = bSetType;
}

bool CRelayFix::GetNetHLTV()
{
	return *m_pNetHLTV;
}

void CRelayFix::SetNetHLTV(bool bSetType)
{
	*m_pNetHLTV = bSetType;
}

int CRelayFix::GetSocketUDP(int nSockIdx)
{
	if (!m_pNetSockets->IsValidIndex(nSockIdx)) {
		return 0;
	}

	return m_pNetSockets->Element(nSockIdx).hUDP;
}

int CRelayFix::GetSocketPort(int nSockIdx)
{
	if (!m_pNetSockets->IsValidIndex(nSockIdx)) {
		return 0;
	}

	return m_pNetSockets->Element(nSockIdx).nPort;
}

bool CRelayFix::IsRelayFeatureEnabled()
{
	if (CommandLine()->CheckParm("+tv_relay")) {
		return true;
	}

	return false;
}

void CRelayFix::NET_CloseSocket(int hSocket, ESocketIndex_t nSockIdx, bool bSockIdxFnPass /*= false*/)
{
	int iSockIdxFnPass = (bSockIdxFnPass && nSockIdx > NS_INVALID) ? nSockIdx : -1;
	((void(__cdecl*)(int, int))(m_pFnNetCloseSocket))(hSocket, iSockIdxFnPass);

	Msg(VSP_LOG_PREFIX "[NET_CloseSocket] hSocket: %d, nSockIdx: %d, bSockIdxFnPass: %d""\n", hSocket, nSockIdx, bSockIdxFnPass);

	if (nSockIdx > NS_INVALID) {
		m_pNetSockets->Element(nSockIdx).nPort = 0;
		m_pNetSockets->Element(nSockIdx).bListening = 0;
		m_pNetSockets->Element(nSockIdx).hUDP = 0;
		m_pNetSockets->Element(nSockIdx).hTCP = 0;

		m_pNetSockets->FastRemove(nSockIdx); // doesn't preserve order
		Msg(VSP_LOG_PREFIX "[NET_CloseSocket] Fast remove all socket index: %d""\n", nSockIdx);
	}
}

void CRelayFix::DestroyDetour()
{
	if (m_pDetour_NetOpenSockets != NULL) {
		m_pDetour_NetOpenSockets->Destroy();
		m_pDetour_NetOpenSockets = NULL;
	}
}
