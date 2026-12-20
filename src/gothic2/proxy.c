/* wsock32.dll の代理: システムの wsock32.dll（SysWOW64）の全関数を中継する（tools/gen_proxy.py で生成） */
#include <windows.h>

#define FUNCS(X) \
    X(AcceptEx) X(EnumProtocolsA) X(EnumProtocolsW) X(GetAcceptExSockaddrs) X(GetAddressByNameA) X(GetAddressByNameW) \
    X(GetNameByTypeA) X(GetNameByTypeW) X(GetServiceA) X(GetServiceW) X(GetTypeByNameA) X(GetTypeByNameW) \
    X(MigrateWinsockConfiguration) X(NPLoadNameSpaces) X(SetServiceA) X(SetServiceW) X(TransmitFile) X(WEP) \
    X(WSAAsyncGetHostByAddr) X(WSAAsyncGetHostByName) X(WSAAsyncGetProtoByName) X(WSAAsyncGetProtoByNumber) X(WSAAsyncGetServByName) X(WSAAsyncGetServByPort) \
    X(WSAAsyncSelect) X(WSACancelAsyncRequest) X(WSACancelBlockingCall) X(WSACleanup) X(WSAGetLastError) X(WSAIsBlocking) \
    X(WSARecvEx) X(WSASetBlockingHook) X(WSASetLastError) X(WSAStartup) X(WSAUnhookBlockingHook) X(WSApSetPostRoutine) \
    X(__WSAFDIsSet) X(accept) X(bind) X(closesocket) X(connect) X(dn_expand) \
    X(gethostbyaddr) X(gethostbyname) X(gethostname) X(getnetbyname) X(getpeername) X(getprotobyname) \
    X(getprotobynumber) X(getservbyname) X(getservbyport) X(getsockname) X(getsockopt) X(htonl) \
    X(htons) X(inet_addr) X(inet_network) X(inet_ntoa) X(ioctlsocket) X(listen) \
    X(ntohl) X(ntohs) X(rcmd) X(recv) X(recvfrom) X(rexec) \
    X(rresvport) X(s_perror) X(select) X(send) X(sendto) X(sethostname) \
    X(setsockopt) X(shutdown) X(socket)

#define DECL(n) void *pf_##n;
FUNCS(DECL)

static HMODULE g_real;

void proxy_init(void)
{
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    lstrcpyA(path + n, "\\wsock32.dll");
    g_real = LoadLibraryA(path);
    if (!g_real) return;
#define LOAD(n) pf_##n = (void*)GetProcAddress(g_real, #n);
    FUNCS(LOAD)
}

#define STUB(n) __declspec(naked) void p_##n(void) { __asm { jmp dword ptr [pf_##n] } }
FUNCS(STUB)
