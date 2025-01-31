#ifndef _INCLUDE_GAMEDATA_VSP_H_
#define _INCLUDE_GAMEDATA_VSP_H_

//HalfLife2.h
#if defined _WIN32
#define SOURCE_BIN_PREFIX ""
#define SOURCE_BIN_SUFFIX ""
#define SOURCE_BIN_EXT ".dll"
#elif defined __linux__
#if SOURCE_ENGINE == SE_HL2DM || SOURCE_ENGINE == SE_DODS || SOURCE_ENGINE == SE_CSS || SOURCE_ENGINE == SE_TF2 \
	|| SOURCE_ENGINE == SE_SDK2013 || SOURCE_ENGINE == SE_LEFT4DEAD2 || SOURCE_ENGINE == SE_NUCLEARDAWN \
	|| SOURCE_ENGINE == SE_BMS || SOURCE_ENGINE == SE_INSURGENCY || SOURCE_ENGINE == SE_DOI
#define SOURCE_BIN_PREFIX ""
#define SOURCE_BIN_SUFFIX "_srv"
#elif SOURCE_ENGINE >= SE_LEFT4DEAD
#define SOURCE_BIN_PREFIX ""
#define SOURCE_BIN_SUFFIX ""
#else
#define SOURCE_BIN_PREFIX ""
#define SOURCE_BIN_SUFFIX "_i486"
#endif
#define SOURCE_BIN_EXT ".so"
#endif

#define SIG_NETOPENSOCKETS				"_Z15NET_OpenSocketsv"
#define SIG_NETOPENSOCKETS_NAME			"NET_OpenSockets"
// void NET_OpenSockets()
// engine_srv.so

#define SIG_NETCLOSOCKET				"_Z15NET_CloseSocketii"
#define SIG_NETCLOSOCKET_NAME			"NET_CloseSocket"
// void NET_CloseSocket(int hSocket, int sock = -1)
// engine_srv.so

#define SIG_BNETDEDICATED				"_ZL13net_dedicated"
#define SIG_BNETDEDICATED_NAME			"net_dedicated"
// static bool net_dedicated = false;
// engine_srv.so

#define SIG_UVECNETSOCKETS				"_ZL11net_sockets"
#define SIG_UVECNETSOCKETS_NAME			"net_sockets"
// static CUtlVector<netsocket_t> net_sockets;
// engine_srv.so

#define SIG_BNETHLTV					"_ZL8net_hltv"
#define SIG_BNETHLTV_NAME				"net_hltv"
// static bool net_hltv = false;
// engine_srv.so

#endif // _INCLUDE_GAMEDATA_VSP_H_