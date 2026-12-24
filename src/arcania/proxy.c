/* winmm.dll の代理: システムの winmm.dll（SysWOW64）の全関数を中継する（tools/gen_proxy.py で生成） */
#include <windows.h>

static HMODULE g_real;
void *pf_CloseDriver;
void *pf_DefDriverProc;
void *pf_DriverCallback;
void *pf_DrvGetModuleHandle;
void *pf_GetDriverModuleHandle;
void *pf_NotifyCallbackData;
void *pf_OpenDriver;
void *pf_PlaySound;
void *pf_PlaySoundA;
void *pf_PlaySoundW;
void *pf_SendDriverMessage;
void *pf_WOW32DriverCallback;
void *pf_WOW32ResolveMultiMediaHandle;
void *pf_WOWAppExit;
void *pf_aux32Message;
void *pf_auxGetDevCapsA;
void *pf_auxGetDevCapsW;
void *pf_auxGetNumDevs;
void *pf_auxGetVolume;
void *pf_auxOutMessage;
void *pf_auxSetVolume;
void *pf_joy32Message;
void *pf_joyConfigChanged;
void *pf_joyGetDevCapsA;
void *pf_joyGetDevCapsW;
void *pf_joyGetNumDevs;
void *pf_joyGetPos;
void *pf_joyGetPosEx;
void *pf_joyGetThreshold;
void *pf_joyReleaseCapture;
void *pf_joySetCapture;
void *pf_joySetThreshold;
void *pf_mci32Message;
void *pf_mciDriverNotify;
void *pf_mciDriverYield;
void *pf_mciExecute;
void *pf_mciFreeCommandResource;
void *pf_mciGetCreatorTask;
void *pf_mciGetDeviceIDA;
void *pf_mciGetDeviceIDFromElementIDA;
void *pf_mciGetDeviceIDFromElementIDW;
void *pf_mciGetDeviceIDW;
void *pf_mciGetDriverData;
void *pf_mciGetErrorStringA;
void *pf_mciGetErrorStringW;
void *pf_mciGetYieldProc;
void *pf_mciLoadCommandResource;
void *pf_mciSendCommandA;
void *pf_mciSendCommandW;
void *pf_mciSendStringA;
void *pf_mciSendStringW;
void *pf_mciSetDriverData;
void *pf_mciSetYieldProc;
void *pf_mid32Message;
void *pf_midiConnect;
void *pf_midiDisconnect;
void *pf_midiInAddBuffer;
void *pf_midiInClose;
void *pf_midiInGetDevCapsA;
void *pf_midiInGetDevCapsW;
void *pf_midiInGetErrorTextA;
void *pf_midiInGetErrorTextW;
void *pf_midiInGetID;
void *pf_midiInGetNumDevs;
void *pf_midiInMessage;
void *pf_midiInOpen;
void *pf_midiInPrepareHeader;
void *pf_midiInReset;
void *pf_midiInStart;
void *pf_midiInStop;
void *pf_midiInUnprepareHeader;
void *pf_midiOutCacheDrumPatches;
void *pf_midiOutCachePatches;
void *pf_midiOutClose;
void *pf_midiOutGetDevCapsA;
void *pf_midiOutGetDevCapsW;
void *pf_midiOutGetErrorTextA;
void *pf_midiOutGetErrorTextW;
void *pf_midiOutGetID;
void *pf_midiOutGetNumDevs;
void *pf_midiOutGetVolume;
void *pf_midiOutLongMsg;
void *pf_midiOutMessage;
void *pf_midiOutOpen;
void *pf_midiOutPrepareHeader;
void *pf_midiOutReset;
void *pf_midiOutSetVolume;
void *pf_midiOutShortMsg;
void *pf_midiOutUnprepareHeader;
void *pf_midiStreamClose;
void *pf_midiStreamOpen;
void *pf_midiStreamOut;
void *pf_midiStreamPause;
void *pf_midiStreamPosition;
void *pf_midiStreamProperty;
void *pf_midiStreamRestart;
void *pf_midiStreamStop;
void *pf_mixerClose;
void *pf_mixerGetControlDetailsA;
void *pf_mixerGetControlDetailsW;
void *pf_mixerGetDevCapsA;
void *pf_mixerGetDevCapsW;
void *pf_mixerGetID;
void *pf_mixerGetLineControlsA;
void *pf_mixerGetLineControlsW;
void *pf_mixerGetLineInfoA;
void *pf_mixerGetLineInfoW;
void *pf_mixerGetNumDevs;
void *pf_mixerMessage;
void *pf_mixerOpen;
void *pf_mixerSetControlDetails;
void *pf_mmDrvInstall;
void *pf_mmGetCurrentTask;
void *pf_mmTaskBlock;
void *pf_mmTaskCreate;
void *pf_mmTaskSignal;
void *pf_mmTaskYield;
void *pf_mmioAdvance;
void *pf_mmioAscend;
void *pf_mmioClose;
void *pf_mmioCreateChunk;
void *pf_mmioDescend;
void *pf_mmioFlush;
void *pf_mmioGetInfo;
void *pf_mmioInstallIOProcA;
void *pf_mmioInstallIOProcW;
void *pf_mmioOpenA;
void *pf_mmioOpenW;
void *pf_mmioRead;
void *pf_mmioRenameA;
void *pf_mmioRenameW;
void *pf_mmioSeek;
void *pf_mmioSendMessage;
void *pf_mmioSetBuffer;
void *pf_mmioSetInfo;
void *pf_mmioStringToFOURCCA;
void *pf_mmioStringToFOURCCW;
void *pf_mmioWrite;
void *pf_mmsystemGetVersion;
void *pf_mod32Message;
void *pf_mxd32Message;
void *pf_sndPlaySoundA;
void *pf_sndPlaySoundW;
void *pf_tid32Message;
void *pf_timeBeginPeriod;
void *pf_timeEndPeriod;
void *pf_timeGetDevCaps;
void *pf_timeGetSystemTime;
void *pf_timeGetTime;
void *pf_timeKillEvent;
void *pf_timeSetEvent;
void *pf_waveInAddBuffer;
void *pf_waveInClose;
void *pf_waveInGetDevCapsA;
void *pf_waveInGetDevCapsW;
void *pf_waveInGetErrorTextA;
void *pf_waveInGetErrorTextW;
void *pf_waveInGetID;
void *pf_waveInGetNumDevs;
void *pf_waveInGetPosition;
void *pf_waveInMessage;
void *pf_waveInOpen;
void *pf_waveInPrepareHeader;
void *pf_waveInReset;
void *pf_waveInStart;
void *pf_waveInStop;
void *pf_waveInUnprepareHeader;
void *pf_waveOutBreakLoop;
void *pf_waveOutClose;
void *pf_waveOutGetDevCapsA;
void *pf_waveOutGetDevCapsW;
void *pf_waveOutGetErrorTextA;
void *pf_waveOutGetErrorTextW;
void *pf_waveOutGetID;
void *pf_waveOutGetNumDevs;
void *pf_waveOutGetPitch;
void *pf_waveOutGetPlaybackRate;
void *pf_waveOutGetPosition;
void *pf_waveOutGetVolume;
void *pf_waveOutMessage;
void *pf_waveOutOpen;
void *pf_waveOutPause;
void *pf_waveOutPrepareHeader;
void *pf_waveOutReset;
void *pf_waveOutRestart;
void *pf_waveOutSetPitch;
void *pf_waveOutSetPlaybackRate;
void *pf_waveOutSetVolume;
void *pf_waveOutUnprepareHeader;
void *pf_waveOutWrite;
void *pf_wid32Message;
void *pf_wod32Message;
void *pf_ord2;

void proxy_init(void)
{
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    lstrcpyA(path + n, "\\winmm.dll");
    g_real = LoadLibraryA(path);
    if (!g_real) return;
    pf_CloseDriver = (void *)GetProcAddress(g_real, "CloseDriver");
    pf_DefDriverProc = (void *)GetProcAddress(g_real, "DefDriverProc");
    pf_DriverCallback = (void *)GetProcAddress(g_real, "DriverCallback");
    pf_DrvGetModuleHandle = (void *)GetProcAddress(g_real, "DrvGetModuleHandle");
    pf_GetDriverModuleHandle = (void *)GetProcAddress(g_real, "GetDriverModuleHandle");
    pf_NotifyCallbackData = (void *)GetProcAddress(g_real, "NotifyCallbackData");
    pf_OpenDriver = (void *)GetProcAddress(g_real, "OpenDriver");
    pf_PlaySound = (void *)GetProcAddress(g_real, "PlaySound");
    pf_PlaySoundA = (void *)GetProcAddress(g_real, "PlaySoundA");
    pf_PlaySoundW = (void *)GetProcAddress(g_real, "PlaySoundW");
    pf_SendDriverMessage = (void *)GetProcAddress(g_real, "SendDriverMessage");
    pf_WOW32DriverCallback = (void *)GetProcAddress(g_real, "WOW32DriverCallback");
    pf_WOW32ResolveMultiMediaHandle = (void *)GetProcAddress(g_real, "WOW32ResolveMultiMediaHandle");
    pf_WOWAppExit = (void *)GetProcAddress(g_real, "WOWAppExit");
    pf_aux32Message = (void *)GetProcAddress(g_real, "aux32Message");
    pf_auxGetDevCapsA = (void *)GetProcAddress(g_real, "auxGetDevCapsA");
    pf_auxGetDevCapsW = (void *)GetProcAddress(g_real, "auxGetDevCapsW");
    pf_auxGetNumDevs = (void *)GetProcAddress(g_real, "auxGetNumDevs");
    pf_auxGetVolume = (void *)GetProcAddress(g_real, "auxGetVolume");
    pf_auxOutMessage = (void *)GetProcAddress(g_real, "auxOutMessage");
    pf_auxSetVolume = (void *)GetProcAddress(g_real, "auxSetVolume");
    pf_joy32Message = (void *)GetProcAddress(g_real, "joy32Message");
    pf_joyConfigChanged = (void *)GetProcAddress(g_real, "joyConfigChanged");
    pf_joyGetDevCapsA = (void *)GetProcAddress(g_real, "joyGetDevCapsA");
    pf_joyGetDevCapsW = (void *)GetProcAddress(g_real, "joyGetDevCapsW");
    pf_joyGetNumDevs = (void *)GetProcAddress(g_real, "joyGetNumDevs");
    pf_joyGetPos = (void *)GetProcAddress(g_real, "joyGetPos");
    pf_joyGetPosEx = (void *)GetProcAddress(g_real, "joyGetPosEx");
    pf_joyGetThreshold = (void *)GetProcAddress(g_real, "joyGetThreshold");
    pf_joyReleaseCapture = (void *)GetProcAddress(g_real, "joyReleaseCapture");
    pf_joySetCapture = (void *)GetProcAddress(g_real, "joySetCapture");
    pf_joySetThreshold = (void *)GetProcAddress(g_real, "joySetThreshold");
    pf_mci32Message = (void *)GetProcAddress(g_real, "mci32Message");
    pf_mciDriverNotify = (void *)GetProcAddress(g_real, "mciDriverNotify");
    pf_mciDriverYield = (void *)GetProcAddress(g_real, "mciDriverYield");
    pf_mciExecute = (void *)GetProcAddress(g_real, "mciExecute");
    pf_mciFreeCommandResource = (void *)GetProcAddress(g_real, "mciFreeCommandResource");
    pf_mciGetCreatorTask = (void *)GetProcAddress(g_real, "mciGetCreatorTask");
    pf_mciGetDeviceIDA = (void *)GetProcAddress(g_real, "mciGetDeviceIDA");
    pf_mciGetDeviceIDFromElementIDA = (void *)GetProcAddress(g_real, "mciGetDeviceIDFromElementIDA");
    pf_mciGetDeviceIDFromElementIDW = (void *)GetProcAddress(g_real, "mciGetDeviceIDFromElementIDW");
    pf_mciGetDeviceIDW = (void *)GetProcAddress(g_real, "mciGetDeviceIDW");
    pf_mciGetDriverData = (void *)GetProcAddress(g_real, "mciGetDriverData");
    pf_mciGetErrorStringA = (void *)GetProcAddress(g_real, "mciGetErrorStringA");
    pf_mciGetErrorStringW = (void *)GetProcAddress(g_real, "mciGetErrorStringW");
    pf_mciGetYieldProc = (void *)GetProcAddress(g_real, "mciGetYieldProc");
    pf_mciLoadCommandResource = (void *)GetProcAddress(g_real, "mciLoadCommandResource");
    pf_mciSendCommandA = (void *)GetProcAddress(g_real, "mciSendCommandA");
    pf_mciSendCommandW = (void *)GetProcAddress(g_real, "mciSendCommandW");
    pf_mciSendStringA = (void *)GetProcAddress(g_real, "mciSendStringA");
    pf_mciSendStringW = (void *)GetProcAddress(g_real, "mciSendStringW");
    pf_mciSetDriverData = (void *)GetProcAddress(g_real, "mciSetDriverData");
    pf_mciSetYieldProc = (void *)GetProcAddress(g_real, "mciSetYieldProc");
    pf_mid32Message = (void *)GetProcAddress(g_real, "mid32Message");
    pf_midiConnect = (void *)GetProcAddress(g_real, "midiConnect");
    pf_midiDisconnect = (void *)GetProcAddress(g_real, "midiDisconnect");
    pf_midiInAddBuffer = (void *)GetProcAddress(g_real, "midiInAddBuffer");
    pf_midiInClose = (void *)GetProcAddress(g_real, "midiInClose");
    pf_midiInGetDevCapsA = (void *)GetProcAddress(g_real, "midiInGetDevCapsA");
    pf_midiInGetDevCapsW = (void *)GetProcAddress(g_real, "midiInGetDevCapsW");
    pf_midiInGetErrorTextA = (void *)GetProcAddress(g_real, "midiInGetErrorTextA");
    pf_midiInGetErrorTextW = (void *)GetProcAddress(g_real, "midiInGetErrorTextW");
    pf_midiInGetID = (void *)GetProcAddress(g_real, "midiInGetID");
    pf_midiInGetNumDevs = (void *)GetProcAddress(g_real, "midiInGetNumDevs");
    pf_midiInMessage = (void *)GetProcAddress(g_real, "midiInMessage");
    pf_midiInOpen = (void *)GetProcAddress(g_real, "midiInOpen");
    pf_midiInPrepareHeader = (void *)GetProcAddress(g_real, "midiInPrepareHeader");
    pf_midiInReset = (void *)GetProcAddress(g_real, "midiInReset");
    pf_midiInStart = (void *)GetProcAddress(g_real, "midiInStart");
    pf_midiInStop = (void *)GetProcAddress(g_real, "midiInStop");
    pf_midiInUnprepareHeader = (void *)GetProcAddress(g_real, "midiInUnprepareHeader");
    pf_midiOutCacheDrumPatches = (void *)GetProcAddress(g_real, "midiOutCacheDrumPatches");
    pf_midiOutCachePatches = (void *)GetProcAddress(g_real, "midiOutCachePatches");
    pf_midiOutClose = (void *)GetProcAddress(g_real, "midiOutClose");
    pf_midiOutGetDevCapsA = (void *)GetProcAddress(g_real, "midiOutGetDevCapsA");
    pf_midiOutGetDevCapsW = (void *)GetProcAddress(g_real, "midiOutGetDevCapsW");
    pf_midiOutGetErrorTextA = (void *)GetProcAddress(g_real, "midiOutGetErrorTextA");
    pf_midiOutGetErrorTextW = (void *)GetProcAddress(g_real, "midiOutGetErrorTextW");
    pf_midiOutGetID = (void *)GetProcAddress(g_real, "midiOutGetID");
    pf_midiOutGetNumDevs = (void *)GetProcAddress(g_real, "midiOutGetNumDevs");
    pf_midiOutGetVolume = (void *)GetProcAddress(g_real, "midiOutGetVolume");
    pf_midiOutLongMsg = (void *)GetProcAddress(g_real, "midiOutLongMsg");
    pf_midiOutMessage = (void *)GetProcAddress(g_real, "midiOutMessage");
    pf_midiOutOpen = (void *)GetProcAddress(g_real, "midiOutOpen");
    pf_midiOutPrepareHeader = (void *)GetProcAddress(g_real, "midiOutPrepareHeader");
    pf_midiOutReset = (void *)GetProcAddress(g_real, "midiOutReset");
    pf_midiOutSetVolume = (void *)GetProcAddress(g_real, "midiOutSetVolume");
    pf_midiOutShortMsg = (void *)GetProcAddress(g_real, "midiOutShortMsg");
    pf_midiOutUnprepareHeader = (void *)GetProcAddress(g_real, "midiOutUnprepareHeader");
    pf_midiStreamClose = (void *)GetProcAddress(g_real, "midiStreamClose");
    pf_midiStreamOpen = (void *)GetProcAddress(g_real, "midiStreamOpen");
    pf_midiStreamOut = (void *)GetProcAddress(g_real, "midiStreamOut");
    pf_midiStreamPause = (void *)GetProcAddress(g_real, "midiStreamPause");
    pf_midiStreamPosition = (void *)GetProcAddress(g_real, "midiStreamPosition");
    pf_midiStreamProperty = (void *)GetProcAddress(g_real, "midiStreamProperty");
    pf_midiStreamRestart = (void *)GetProcAddress(g_real, "midiStreamRestart");
    pf_midiStreamStop = (void *)GetProcAddress(g_real, "midiStreamStop");
    pf_mixerClose = (void *)GetProcAddress(g_real, "mixerClose");
    pf_mixerGetControlDetailsA = (void *)GetProcAddress(g_real, "mixerGetControlDetailsA");
    pf_mixerGetControlDetailsW = (void *)GetProcAddress(g_real, "mixerGetControlDetailsW");
    pf_mixerGetDevCapsA = (void *)GetProcAddress(g_real, "mixerGetDevCapsA");
    pf_mixerGetDevCapsW = (void *)GetProcAddress(g_real, "mixerGetDevCapsW");
    pf_mixerGetID = (void *)GetProcAddress(g_real, "mixerGetID");
    pf_mixerGetLineControlsA = (void *)GetProcAddress(g_real, "mixerGetLineControlsA");
    pf_mixerGetLineControlsW = (void *)GetProcAddress(g_real, "mixerGetLineControlsW");
    pf_mixerGetLineInfoA = (void *)GetProcAddress(g_real, "mixerGetLineInfoA");
    pf_mixerGetLineInfoW = (void *)GetProcAddress(g_real, "mixerGetLineInfoW");
    pf_mixerGetNumDevs = (void *)GetProcAddress(g_real, "mixerGetNumDevs");
    pf_mixerMessage = (void *)GetProcAddress(g_real, "mixerMessage");
    pf_mixerOpen = (void *)GetProcAddress(g_real, "mixerOpen");
    pf_mixerSetControlDetails = (void *)GetProcAddress(g_real, "mixerSetControlDetails");
    pf_mmDrvInstall = (void *)GetProcAddress(g_real, "mmDrvInstall");
    pf_mmGetCurrentTask = (void *)GetProcAddress(g_real, "mmGetCurrentTask");
    pf_mmTaskBlock = (void *)GetProcAddress(g_real, "mmTaskBlock");
    pf_mmTaskCreate = (void *)GetProcAddress(g_real, "mmTaskCreate");
    pf_mmTaskSignal = (void *)GetProcAddress(g_real, "mmTaskSignal");
    pf_mmTaskYield = (void *)GetProcAddress(g_real, "mmTaskYield");
    pf_mmioAdvance = (void *)GetProcAddress(g_real, "mmioAdvance");
    pf_mmioAscend = (void *)GetProcAddress(g_real, "mmioAscend");
    pf_mmioClose = (void *)GetProcAddress(g_real, "mmioClose");
    pf_mmioCreateChunk = (void *)GetProcAddress(g_real, "mmioCreateChunk");
    pf_mmioDescend = (void *)GetProcAddress(g_real, "mmioDescend");
    pf_mmioFlush = (void *)GetProcAddress(g_real, "mmioFlush");
    pf_mmioGetInfo = (void *)GetProcAddress(g_real, "mmioGetInfo");
    pf_mmioInstallIOProcA = (void *)GetProcAddress(g_real, "mmioInstallIOProcA");
    pf_mmioInstallIOProcW = (void *)GetProcAddress(g_real, "mmioInstallIOProcW");
    pf_mmioOpenA = (void *)GetProcAddress(g_real, "mmioOpenA");
    pf_mmioOpenW = (void *)GetProcAddress(g_real, "mmioOpenW");
    pf_mmioRead = (void *)GetProcAddress(g_real, "mmioRead");
    pf_mmioRenameA = (void *)GetProcAddress(g_real, "mmioRenameA");
    pf_mmioRenameW = (void *)GetProcAddress(g_real, "mmioRenameW");
    pf_mmioSeek = (void *)GetProcAddress(g_real, "mmioSeek");
    pf_mmioSendMessage = (void *)GetProcAddress(g_real, "mmioSendMessage");
    pf_mmioSetBuffer = (void *)GetProcAddress(g_real, "mmioSetBuffer");
    pf_mmioSetInfo = (void *)GetProcAddress(g_real, "mmioSetInfo");
    pf_mmioStringToFOURCCA = (void *)GetProcAddress(g_real, "mmioStringToFOURCCA");
    pf_mmioStringToFOURCCW = (void *)GetProcAddress(g_real, "mmioStringToFOURCCW");
    pf_mmioWrite = (void *)GetProcAddress(g_real, "mmioWrite");
    pf_mmsystemGetVersion = (void *)GetProcAddress(g_real, "mmsystemGetVersion");
    pf_mod32Message = (void *)GetProcAddress(g_real, "mod32Message");
    pf_mxd32Message = (void *)GetProcAddress(g_real, "mxd32Message");
    pf_sndPlaySoundA = (void *)GetProcAddress(g_real, "sndPlaySoundA");
    pf_sndPlaySoundW = (void *)GetProcAddress(g_real, "sndPlaySoundW");
    pf_tid32Message = (void *)GetProcAddress(g_real, "tid32Message");
    pf_timeBeginPeriod = (void *)GetProcAddress(g_real, "timeBeginPeriod");
    pf_timeEndPeriod = (void *)GetProcAddress(g_real, "timeEndPeriod");
    pf_timeGetDevCaps = (void *)GetProcAddress(g_real, "timeGetDevCaps");
    pf_timeGetSystemTime = (void *)GetProcAddress(g_real, "timeGetSystemTime");
    pf_timeGetTime = (void *)GetProcAddress(g_real, "timeGetTime");
    pf_timeKillEvent = (void *)GetProcAddress(g_real, "timeKillEvent");
    pf_timeSetEvent = (void *)GetProcAddress(g_real, "timeSetEvent");
    pf_waveInAddBuffer = (void *)GetProcAddress(g_real, "waveInAddBuffer");
    pf_waveInClose = (void *)GetProcAddress(g_real, "waveInClose");
    pf_waveInGetDevCapsA = (void *)GetProcAddress(g_real, "waveInGetDevCapsA");
    pf_waveInGetDevCapsW = (void *)GetProcAddress(g_real, "waveInGetDevCapsW");
    pf_waveInGetErrorTextA = (void *)GetProcAddress(g_real, "waveInGetErrorTextA");
    pf_waveInGetErrorTextW = (void *)GetProcAddress(g_real, "waveInGetErrorTextW");
    pf_waveInGetID = (void *)GetProcAddress(g_real, "waveInGetID");
    pf_waveInGetNumDevs = (void *)GetProcAddress(g_real, "waveInGetNumDevs");
    pf_waveInGetPosition = (void *)GetProcAddress(g_real, "waveInGetPosition");
    pf_waveInMessage = (void *)GetProcAddress(g_real, "waveInMessage");
    pf_waveInOpen = (void *)GetProcAddress(g_real, "waveInOpen");
    pf_waveInPrepareHeader = (void *)GetProcAddress(g_real, "waveInPrepareHeader");
    pf_waveInReset = (void *)GetProcAddress(g_real, "waveInReset");
    pf_waveInStart = (void *)GetProcAddress(g_real, "waveInStart");
    pf_waveInStop = (void *)GetProcAddress(g_real, "waveInStop");
    pf_waveInUnprepareHeader = (void *)GetProcAddress(g_real, "waveInUnprepareHeader");
    pf_waveOutBreakLoop = (void *)GetProcAddress(g_real, "waveOutBreakLoop");
    pf_waveOutClose = (void *)GetProcAddress(g_real, "waveOutClose");
    pf_waveOutGetDevCapsA = (void *)GetProcAddress(g_real, "waveOutGetDevCapsA");
    pf_waveOutGetDevCapsW = (void *)GetProcAddress(g_real, "waveOutGetDevCapsW");
    pf_waveOutGetErrorTextA = (void *)GetProcAddress(g_real, "waveOutGetErrorTextA");
    pf_waveOutGetErrorTextW = (void *)GetProcAddress(g_real, "waveOutGetErrorTextW");
    pf_waveOutGetID = (void *)GetProcAddress(g_real, "waveOutGetID");
    pf_waveOutGetNumDevs = (void *)GetProcAddress(g_real, "waveOutGetNumDevs");
    pf_waveOutGetPitch = (void *)GetProcAddress(g_real, "waveOutGetPitch");
    pf_waveOutGetPlaybackRate = (void *)GetProcAddress(g_real, "waveOutGetPlaybackRate");
    pf_waveOutGetPosition = (void *)GetProcAddress(g_real, "waveOutGetPosition");
    pf_waveOutGetVolume = (void *)GetProcAddress(g_real, "waveOutGetVolume");
    pf_waveOutMessage = (void *)GetProcAddress(g_real, "waveOutMessage");
    pf_waveOutOpen = (void *)GetProcAddress(g_real, "waveOutOpen");
    pf_waveOutPause = (void *)GetProcAddress(g_real, "waveOutPause");
    pf_waveOutPrepareHeader = (void *)GetProcAddress(g_real, "waveOutPrepareHeader");
    pf_waveOutReset = (void *)GetProcAddress(g_real, "waveOutReset");
    pf_waveOutRestart = (void *)GetProcAddress(g_real, "waveOutRestart");
    pf_waveOutSetPitch = (void *)GetProcAddress(g_real, "waveOutSetPitch");
    pf_waveOutSetPlaybackRate = (void *)GetProcAddress(g_real, "waveOutSetPlaybackRate");
    pf_waveOutSetVolume = (void *)GetProcAddress(g_real, "waveOutSetVolume");
    pf_waveOutUnprepareHeader = (void *)GetProcAddress(g_real, "waveOutUnprepareHeader");
    pf_waveOutWrite = (void *)GetProcAddress(g_real, "waveOutWrite");
    pf_wid32Message = (void *)GetProcAddress(g_real, "wid32Message");
    pf_wod32Message = (void *)GetProcAddress(g_real, "wod32Message");
    pf_ord2 = (void *)GetProcAddress(g_real, (LPCSTR)2);
}

__declspec(naked) void p_CloseDriver(void) { __asm { jmp dword ptr [pf_CloseDriver] } }
__declspec(naked) void p_DefDriverProc(void) { __asm { jmp dword ptr [pf_DefDriverProc] } }
__declspec(naked) void p_DriverCallback(void) { __asm { jmp dword ptr [pf_DriverCallback] } }
__declspec(naked) void p_DrvGetModuleHandle(void) { __asm { jmp dword ptr [pf_DrvGetModuleHandle] } }
__declspec(naked) void p_GetDriverModuleHandle(void) { __asm { jmp dword ptr [pf_GetDriverModuleHandle] } }
__declspec(naked) void p_NotifyCallbackData(void) { __asm { jmp dword ptr [pf_NotifyCallbackData] } }
__declspec(naked) void p_OpenDriver(void) { __asm { jmp dword ptr [pf_OpenDriver] } }
__declspec(naked) void p_PlaySound(void) { __asm { jmp dword ptr [pf_PlaySound] } }
__declspec(naked) void p_PlaySoundA(void) { __asm { jmp dword ptr [pf_PlaySoundA] } }
__declspec(naked) void p_PlaySoundW(void) { __asm { jmp dword ptr [pf_PlaySoundW] } }
__declspec(naked) void p_SendDriverMessage(void) { __asm { jmp dword ptr [pf_SendDriverMessage] } }
__declspec(naked) void p_WOW32DriverCallback(void) { __asm { jmp dword ptr [pf_WOW32DriverCallback] } }
__declspec(naked) void p_WOW32ResolveMultiMediaHandle(void) { __asm { jmp dword ptr [pf_WOW32ResolveMultiMediaHandle] } }
__declspec(naked) void p_WOWAppExit(void) { __asm { jmp dword ptr [pf_WOWAppExit] } }
__declspec(naked) void p_aux32Message(void) { __asm { jmp dword ptr [pf_aux32Message] } }
__declspec(naked) void p_auxGetDevCapsA(void) { __asm { jmp dword ptr [pf_auxGetDevCapsA] } }
__declspec(naked) void p_auxGetDevCapsW(void) { __asm { jmp dword ptr [pf_auxGetDevCapsW] } }
__declspec(naked) void p_auxGetNumDevs(void) { __asm { jmp dword ptr [pf_auxGetNumDevs] } }
__declspec(naked) void p_auxGetVolume(void) { __asm { jmp dword ptr [pf_auxGetVolume] } }
__declspec(naked) void p_auxOutMessage(void) { __asm { jmp dword ptr [pf_auxOutMessage] } }
__declspec(naked) void p_auxSetVolume(void) { __asm { jmp dword ptr [pf_auxSetVolume] } }
__declspec(naked) void p_joy32Message(void) { __asm { jmp dword ptr [pf_joy32Message] } }
__declspec(naked) void p_joyConfigChanged(void) { __asm { jmp dword ptr [pf_joyConfigChanged] } }
__declspec(naked) void p_joyGetDevCapsA(void) { __asm { jmp dword ptr [pf_joyGetDevCapsA] } }
__declspec(naked) void p_joyGetDevCapsW(void) { __asm { jmp dword ptr [pf_joyGetDevCapsW] } }
__declspec(naked) void p_joyGetNumDevs(void) { __asm { jmp dword ptr [pf_joyGetNumDevs] } }
__declspec(naked) void p_joyGetPos(void) { __asm { jmp dword ptr [pf_joyGetPos] } }
__declspec(naked) void p_joyGetPosEx(void) { __asm { jmp dword ptr [pf_joyGetPosEx] } }
__declspec(naked) void p_joyGetThreshold(void) { __asm { jmp dword ptr [pf_joyGetThreshold] } }
__declspec(naked) void p_joyReleaseCapture(void) { __asm { jmp dword ptr [pf_joyReleaseCapture] } }
__declspec(naked) void p_joySetCapture(void) { __asm { jmp dword ptr [pf_joySetCapture] } }
__declspec(naked) void p_joySetThreshold(void) { __asm { jmp dword ptr [pf_joySetThreshold] } }
__declspec(naked) void p_mci32Message(void) { __asm { jmp dword ptr [pf_mci32Message] } }
__declspec(naked) void p_mciDriverNotify(void) { __asm { jmp dword ptr [pf_mciDriverNotify] } }
__declspec(naked) void p_mciDriverYield(void) { __asm { jmp dword ptr [pf_mciDriverYield] } }
__declspec(naked) void p_mciExecute(void) { __asm { jmp dword ptr [pf_mciExecute] } }
__declspec(naked) void p_mciFreeCommandResource(void) { __asm { jmp dword ptr [pf_mciFreeCommandResource] } }
__declspec(naked) void p_mciGetCreatorTask(void) { __asm { jmp dword ptr [pf_mciGetCreatorTask] } }
__declspec(naked) void p_mciGetDeviceIDA(void) { __asm { jmp dword ptr [pf_mciGetDeviceIDA] } }
__declspec(naked) void p_mciGetDeviceIDFromElementIDA(void) { __asm { jmp dword ptr [pf_mciGetDeviceIDFromElementIDA] } }
__declspec(naked) void p_mciGetDeviceIDFromElementIDW(void) { __asm { jmp dword ptr [pf_mciGetDeviceIDFromElementIDW] } }
__declspec(naked) void p_mciGetDeviceIDW(void) { __asm { jmp dword ptr [pf_mciGetDeviceIDW] } }
__declspec(naked) void p_mciGetDriverData(void) { __asm { jmp dword ptr [pf_mciGetDriverData] } }
__declspec(naked) void p_mciGetErrorStringA(void) { __asm { jmp dword ptr [pf_mciGetErrorStringA] } }
__declspec(naked) void p_mciGetErrorStringW(void) { __asm { jmp dword ptr [pf_mciGetErrorStringW] } }
__declspec(naked) void p_mciGetYieldProc(void) { __asm { jmp dword ptr [pf_mciGetYieldProc] } }
__declspec(naked) void p_mciLoadCommandResource(void) { __asm { jmp dword ptr [pf_mciLoadCommandResource] } }
__declspec(naked) void p_mciSendCommandA(void) { __asm { jmp dword ptr [pf_mciSendCommandA] } }
__declspec(naked) void p_mciSendCommandW(void) { __asm { jmp dword ptr [pf_mciSendCommandW] } }
__declspec(naked) void p_mciSendStringA(void) { __asm { jmp dword ptr [pf_mciSendStringA] } }
__declspec(naked) void p_mciSendStringW(void) { __asm { jmp dword ptr [pf_mciSendStringW] } }
__declspec(naked) void p_mciSetDriverData(void) { __asm { jmp dword ptr [pf_mciSetDriverData] } }
__declspec(naked) void p_mciSetYieldProc(void) { __asm { jmp dword ptr [pf_mciSetYieldProc] } }
__declspec(naked) void p_mid32Message(void) { __asm { jmp dword ptr [pf_mid32Message] } }
__declspec(naked) void p_midiConnect(void) { __asm { jmp dword ptr [pf_midiConnect] } }
__declspec(naked) void p_midiDisconnect(void) { __asm { jmp dword ptr [pf_midiDisconnect] } }
__declspec(naked) void p_midiInAddBuffer(void) { __asm { jmp dword ptr [pf_midiInAddBuffer] } }
__declspec(naked) void p_midiInClose(void) { __asm { jmp dword ptr [pf_midiInClose] } }
__declspec(naked) void p_midiInGetDevCapsA(void) { __asm { jmp dword ptr [pf_midiInGetDevCapsA] } }
__declspec(naked) void p_midiInGetDevCapsW(void) { __asm { jmp dword ptr [pf_midiInGetDevCapsW] } }
__declspec(naked) void p_midiInGetErrorTextA(void) { __asm { jmp dword ptr [pf_midiInGetErrorTextA] } }
__declspec(naked) void p_midiInGetErrorTextW(void) { __asm { jmp dword ptr [pf_midiInGetErrorTextW] } }
__declspec(naked) void p_midiInGetID(void) { __asm { jmp dword ptr [pf_midiInGetID] } }
__declspec(naked) void p_midiInGetNumDevs(void) { __asm { jmp dword ptr [pf_midiInGetNumDevs] } }
__declspec(naked) void p_midiInMessage(void) { __asm { jmp dword ptr [pf_midiInMessage] } }
__declspec(naked) void p_midiInOpen(void) { __asm { jmp dword ptr [pf_midiInOpen] } }
__declspec(naked) void p_midiInPrepareHeader(void) { __asm { jmp dword ptr [pf_midiInPrepareHeader] } }
__declspec(naked) void p_midiInReset(void) { __asm { jmp dword ptr [pf_midiInReset] } }
__declspec(naked) void p_midiInStart(void) { __asm { jmp dword ptr [pf_midiInStart] } }
__declspec(naked) void p_midiInStop(void) { __asm { jmp dword ptr [pf_midiInStop] } }
__declspec(naked) void p_midiInUnprepareHeader(void) { __asm { jmp dword ptr [pf_midiInUnprepareHeader] } }
__declspec(naked) void p_midiOutCacheDrumPatches(void) { __asm { jmp dword ptr [pf_midiOutCacheDrumPatches] } }
__declspec(naked) void p_midiOutCachePatches(void) { __asm { jmp dword ptr [pf_midiOutCachePatches] } }
__declspec(naked) void p_midiOutClose(void) { __asm { jmp dword ptr [pf_midiOutClose] } }
__declspec(naked) void p_midiOutGetDevCapsA(void) { __asm { jmp dword ptr [pf_midiOutGetDevCapsA] } }
__declspec(naked) void p_midiOutGetDevCapsW(void) { __asm { jmp dword ptr [pf_midiOutGetDevCapsW] } }
__declspec(naked) void p_midiOutGetErrorTextA(void) { __asm { jmp dword ptr [pf_midiOutGetErrorTextA] } }
__declspec(naked) void p_midiOutGetErrorTextW(void) { __asm { jmp dword ptr [pf_midiOutGetErrorTextW] } }
__declspec(naked) void p_midiOutGetID(void) { __asm { jmp dword ptr [pf_midiOutGetID] } }
__declspec(naked) void p_midiOutGetNumDevs(void) { __asm { jmp dword ptr [pf_midiOutGetNumDevs] } }
__declspec(naked) void p_midiOutGetVolume(void) { __asm { jmp dword ptr [pf_midiOutGetVolume] } }
__declspec(naked) void p_midiOutLongMsg(void) { __asm { jmp dword ptr [pf_midiOutLongMsg] } }
__declspec(naked) void p_midiOutMessage(void) { __asm { jmp dword ptr [pf_midiOutMessage] } }
__declspec(naked) void p_midiOutOpen(void) { __asm { jmp dword ptr [pf_midiOutOpen] } }
__declspec(naked) void p_midiOutPrepareHeader(void) { __asm { jmp dword ptr [pf_midiOutPrepareHeader] } }
__declspec(naked) void p_midiOutReset(void) { __asm { jmp dword ptr [pf_midiOutReset] } }
__declspec(naked) void p_midiOutSetVolume(void) { __asm { jmp dword ptr [pf_midiOutSetVolume] } }
__declspec(naked) void p_midiOutShortMsg(void) { __asm { jmp dword ptr [pf_midiOutShortMsg] } }
__declspec(naked) void p_midiOutUnprepareHeader(void) { __asm { jmp dword ptr [pf_midiOutUnprepareHeader] } }
__declspec(naked) void p_midiStreamClose(void) { __asm { jmp dword ptr [pf_midiStreamClose] } }
__declspec(naked) void p_midiStreamOpen(void) { __asm { jmp dword ptr [pf_midiStreamOpen] } }
__declspec(naked) void p_midiStreamOut(void) { __asm { jmp dword ptr [pf_midiStreamOut] } }
__declspec(naked) void p_midiStreamPause(void) { __asm { jmp dword ptr [pf_midiStreamPause] } }
__declspec(naked) void p_midiStreamPosition(void) { __asm { jmp dword ptr [pf_midiStreamPosition] } }
__declspec(naked) void p_midiStreamProperty(void) { __asm { jmp dword ptr [pf_midiStreamProperty] } }
__declspec(naked) void p_midiStreamRestart(void) { __asm { jmp dword ptr [pf_midiStreamRestart] } }
__declspec(naked) void p_midiStreamStop(void) { __asm { jmp dword ptr [pf_midiStreamStop] } }
__declspec(naked) void p_mixerClose(void) { __asm { jmp dword ptr [pf_mixerClose] } }
__declspec(naked) void p_mixerGetControlDetailsA(void) { __asm { jmp dword ptr [pf_mixerGetControlDetailsA] } }
__declspec(naked) void p_mixerGetControlDetailsW(void) { __asm { jmp dword ptr [pf_mixerGetControlDetailsW] } }
__declspec(naked) void p_mixerGetDevCapsA(void) { __asm { jmp dword ptr [pf_mixerGetDevCapsA] } }
__declspec(naked) void p_mixerGetDevCapsW(void) { __asm { jmp dword ptr [pf_mixerGetDevCapsW] } }
__declspec(naked) void p_mixerGetID(void) { __asm { jmp dword ptr [pf_mixerGetID] } }
__declspec(naked) void p_mixerGetLineControlsA(void) { __asm { jmp dword ptr [pf_mixerGetLineControlsA] } }
__declspec(naked) void p_mixerGetLineControlsW(void) { __asm { jmp dword ptr [pf_mixerGetLineControlsW] } }
__declspec(naked) void p_mixerGetLineInfoA(void) { __asm { jmp dword ptr [pf_mixerGetLineInfoA] } }
__declspec(naked) void p_mixerGetLineInfoW(void) { __asm { jmp dword ptr [pf_mixerGetLineInfoW] } }
__declspec(naked) void p_mixerGetNumDevs(void) { __asm { jmp dword ptr [pf_mixerGetNumDevs] } }
__declspec(naked) void p_mixerMessage(void) { __asm { jmp dword ptr [pf_mixerMessage] } }
__declspec(naked) void p_mixerOpen(void) { __asm { jmp dword ptr [pf_mixerOpen] } }
__declspec(naked) void p_mixerSetControlDetails(void) { __asm { jmp dword ptr [pf_mixerSetControlDetails] } }
__declspec(naked) void p_mmDrvInstall(void) { __asm { jmp dword ptr [pf_mmDrvInstall] } }
__declspec(naked) void p_mmGetCurrentTask(void) { __asm { jmp dword ptr [pf_mmGetCurrentTask] } }
__declspec(naked) void p_mmTaskBlock(void) { __asm { jmp dword ptr [pf_mmTaskBlock] } }
__declspec(naked) void p_mmTaskCreate(void) { __asm { jmp dword ptr [pf_mmTaskCreate] } }
__declspec(naked) void p_mmTaskSignal(void) { __asm { jmp dword ptr [pf_mmTaskSignal] } }
__declspec(naked) void p_mmTaskYield(void) { __asm { jmp dword ptr [pf_mmTaskYield] } }
__declspec(naked) void p_mmioAdvance(void) { __asm { jmp dword ptr [pf_mmioAdvance] } }
__declspec(naked) void p_mmioAscend(void) { __asm { jmp dword ptr [pf_mmioAscend] } }
__declspec(naked) void p_mmioClose(void) { __asm { jmp dword ptr [pf_mmioClose] } }
__declspec(naked) void p_mmioCreateChunk(void) { __asm { jmp dword ptr [pf_mmioCreateChunk] } }
__declspec(naked) void p_mmioDescend(void) { __asm { jmp dword ptr [pf_mmioDescend] } }
__declspec(naked) void p_mmioFlush(void) { __asm { jmp dword ptr [pf_mmioFlush] } }
__declspec(naked) void p_mmioGetInfo(void) { __asm { jmp dword ptr [pf_mmioGetInfo] } }
__declspec(naked) void p_mmioInstallIOProcA(void) { __asm { jmp dword ptr [pf_mmioInstallIOProcA] } }
__declspec(naked) void p_mmioInstallIOProcW(void) { __asm { jmp dword ptr [pf_mmioInstallIOProcW] } }
__declspec(naked) void p_mmioOpenA(void) { __asm { jmp dword ptr [pf_mmioOpenA] } }
__declspec(naked) void p_mmioOpenW(void) { __asm { jmp dword ptr [pf_mmioOpenW] } }
__declspec(naked) void p_mmioRead(void) { __asm { jmp dword ptr [pf_mmioRead] } }
__declspec(naked) void p_mmioRenameA(void) { __asm { jmp dword ptr [pf_mmioRenameA] } }
__declspec(naked) void p_mmioRenameW(void) { __asm { jmp dword ptr [pf_mmioRenameW] } }
__declspec(naked) void p_mmioSeek(void) { __asm { jmp dword ptr [pf_mmioSeek] } }
__declspec(naked) void p_mmioSendMessage(void) { __asm { jmp dword ptr [pf_mmioSendMessage] } }
__declspec(naked) void p_mmioSetBuffer(void) { __asm { jmp dword ptr [pf_mmioSetBuffer] } }
__declspec(naked) void p_mmioSetInfo(void) { __asm { jmp dword ptr [pf_mmioSetInfo] } }
__declspec(naked) void p_mmioStringToFOURCCA(void) { __asm { jmp dword ptr [pf_mmioStringToFOURCCA] } }
__declspec(naked) void p_mmioStringToFOURCCW(void) { __asm { jmp dword ptr [pf_mmioStringToFOURCCW] } }
__declspec(naked) void p_mmioWrite(void) { __asm { jmp dword ptr [pf_mmioWrite] } }
__declspec(naked) void p_mmsystemGetVersion(void) { __asm { jmp dword ptr [pf_mmsystemGetVersion] } }
__declspec(naked) void p_mod32Message(void) { __asm { jmp dword ptr [pf_mod32Message] } }
__declspec(naked) void p_mxd32Message(void) { __asm { jmp dword ptr [pf_mxd32Message] } }
__declspec(naked) void p_sndPlaySoundA(void) { __asm { jmp dword ptr [pf_sndPlaySoundA] } }
__declspec(naked) void p_sndPlaySoundW(void) { __asm { jmp dword ptr [pf_sndPlaySoundW] } }
__declspec(naked) void p_tid32Message(void) { __asm { jmp dword ptr [pf_tid32Message] } }
__declspec(naked) void p_timeBeginPeriod(void) { __asm { jmp dword ptr [pf_timeBeginPeriod] } }
__declspec(naked) void p_timeEndPeriod(void) { __asm { jmp dword ptr [pf_timeEndPeriod] } }
__declspec(naked) void p_timeGetDevCaps(void) { __asm { jmp dword ptr [pf_timeGetDevCaps] } }
__declspec(naked) void p_timeGetSystemTime(void) { __asm { jmp dword ptr [pf_timeGetSystemTime] } }
__declspec(naked) void p_timeGetTime(void) { __asm { jmp dword ptr [pf_timeGetTime] } }
__declspec(naked) void p_timeKillEvent(void) { __asm { jmp dword ptr [pf_timeKillEvent] } }
__declspec(naked) void p_timeSetEvent(void) { __asm { jmp dword ptr [pf_timeSetEvent] } }
__declspec(naked) void p_waveInAddBuffer(void) { __asm { jmp dword ptr [pf_waveInAddBuffer] } }
__declspec(naked) void p_waveInClose(void) { __asm { jmp dword ptr [pf_waveInClose] } }
__declspec(naked) void p_waveInGetDevCapsA(void) { __asm { jmp dword ptr [pf_waveInGetDevCapsA] } }
__declspec(naked) void p_waveInGetDevCapsW(void) { __asm { jmp dword ptr [pf_waveInGetDevCapsW] } }
__declspec(naked) void p_waveInGetErrorTextA(void) { __asm { jmp dword ptr [pf_waveInGetErrorTextA] } }
__declspec(naked) void p_waveInGetErrorTextW(void) { __asm { jmp dword ptr [pf_waveInGetErrorTextW] } }
__declspec(naked) void p_waveInGetID(void) { __asm { jmp dword ptr [pf_waveInGetID] } }
__declspec(naked) void p_waveInGetNumDevs(void) { __asm { jmp dword ptr [pf_waveInGetNumDevs] } }
__declspec(naked) void p_waveInGetPosition(void) { __asm { jmp dword ptr [pf_waveInGetPosition] } }
__declspec(naked) void p_waveInMessage(void) { __asm { jmp dword ptr [pf_waveInMessage] } }
__declspec(naked) void p_waveInOpen(void) { __asm { jmp dword ptr [pf_waveInOpen] } }
__declspec(naked) void p_waveInPrepareHeader(void) { __asm { jmp dword ptr [pf_waveInPrepareHeader] } }
__declspec(naked) void p_waveInReset(void) { __asm { jmp dword ptr [pf_waveInReset] } }
__declspec(naked) void p_waveInStart(void) { __asm { jmp dword ptr [pf_waveInStart] } }
__declspec(naked) void p_waveInStop(void) { __asm { jmp dword ptr [pf_waveInStop] } }
__declspec(naked) void p_waveInUnprepareHeader(void) { __asm { jmp dword ptr [pf_waveInUnprepareHeader] } }
__declspec(naked) void p_waveOutBreakLoop(void) { __asm { jmp dword ptr [pf_waveOutBreakLoop] } }
__declspec(naked) void p_waveOutClose(void) { __asm { jmp dword ptr [pf_waveOutClose] } }
__declspec(naked) void p_waveOutGetDevCapsA(void) { __asm { jmp dword ptr [pf_waveOutGetDevCapsA] } }
__declspec(naked) void p_waveOutGetDevCapsW(void) { __asm { jmp dword ptr [pf_waveOutGetDevCapsW] } }
__declspec(naked) void p_waveOutGetErrorTextA(void) { __asm { jmp dword ptr [pf_waveOutGetErrorTextA] } }
__declspec(naked) void p_waveOutGetErrorTextW(void) { __asm { jmp dword ptr [pf_waveOutGetErrorTextW] } }
__declspec(naked) void p_waveOutGetID(void) { __asm { jmp dword ptr [pf_waveOutGetID] } }
__declspec(naked) void p_waveOutGetNumDevs(void) { __asm { jmp dword ptr [pf_waveOutGetNumDevs] } }
__declspec(naked) void p_waveOutGetPitch(void) { __asm { jmp dword ptr [pf_waveOutGetPitch] } }
__declspec(naked) void p_waveOutGetPlaybackRate(void) { __asm { jmp dword ptr [pf_waveOutGetPlaybackRate] } }
__declspec(naked) void p_waveOutGetPosition(void) { __asm { jmp dword ptr [pf_waveOutGetPosition] } }
__declspec(naked) void p_waveOutGetVolume(void) { __asm { jmp dword ptr [pf_waveOutGetVolume] } }
__declspec(naked) void p_waveOutMessage(void) { __asm { jmp dword ptr [pf_waveOutMessage] } }
__declspec(naked) void p_waveOutOpen(void) { __asm { jmp dword ptr [pf_waveOutOpen] } }
__declspec(naked) void p_waveOutPause(void) { __asm { jmp dword ptr [pf_waveOutPause] } }
__declspec(naked) void p_waveOutPrepareHeader(void) { __asm { jmp dword ptr [pf_waveOutPrepareHeader] } }
__declspec(naked) void p_waveOutReset(void) { __asm { jmp dword ptr [pf_waveOutReset] } }
__declspec(naked) void p_waveOutRestart(void) { __asm { jmp dword ptr [pf_waveOutRestart] } }
__declspec(naked) void p_waveOutSetPitch(void) { __asm { jmp dword ptr [pf_waveOutSetPitch] } }
__declspec(naked) void p_waveOutSetPlaybackRate(void) { __asm { jmp dword ptr [pf_waveOutSetPlaybackRate] } }
__declspec(naked) void p_waveOutSetVolume(void) { __asm { jmp dword ptr [pf_waveOutSetVolume] } }
__declspec(naked) void p_waveOutUnprepareHeader(void) { __asm { jmp dword ptr [pf_waveOutUnprepareHeader] } }
__declspec(naked) void p_waveOutWrite(void) { __asm { jmp dword ptr [pf_waveOutWrite] } }
__declspec(naked) void p_wid32Message(void) { __asm { jmp dword ptr [pf_wid32Message] } }
__declspec(naked) void p_wod32Message(void) { __asm { jmp dword ptr [pf_wod32Message] } }
__declspec(naked) void p_ord2(void) { __asm { jmp dword ptr [pf_ord2] } }
