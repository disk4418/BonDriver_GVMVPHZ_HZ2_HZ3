// SPDX-License-Identifier: MIT
// Standard IBonDriver2 interface (compatible with TVTest / EDCB / BonDriver ecosystem)
#pragma once

#include "IBonDriver.h"

class IBonDriver2 : public IBonDriver {
public:
    virtual LPCTSTR GetTunerName(void) = 0;

    virtual const BOOL IsTunerOpening(void) = 0;

    virtual LPCTSTR EnumTuningSpace(const DWORD dwSpace) = 0;
    virtual LPCTSTR EnumChannelName(const DWORD dwSpace, const DWORD dwChannel) = 0;

    virtual const BOOL SetChannel(const DWORD dwSpace, const DWORD dwChannel) = 0;

    virtual const DWORD GetCurSpace(void) = 0;
    virtual const DWORD GetCurChannel(void) = 0;

    // IBonDriver
    virtual const BOOL OpenTuner(void) = 0;
    virtual void CloseTuner(void) = 0;

    virtual const BOOL SetChannel(const BYTE bCh) = 0;
    virtual const float GetSignalLevel(void) = 0;

    virtual const DWORD WaitTsStream(const DWORD dwTimeOut = 0) = 0;
    virtual const DWORD GetReadyCount(void) = 0;

#if defined(_MSC_VER)
    virtual const BOOL GetTsStream(BYTE *pDst, DWORD *pdwSize, DWORD *pdwRemain) = 0;
    virtual const BOOL GetTsStream(BYTE **ppDst, DWORD *pdwSize, DWORD *pdwRemain) = 0;
#else
    // MSVC (TVTest / EDCB) places overloaded virtual functions in the vtable in
    // REVERSE declaration order. GCC / MinGW uses declaration order, so the two
    // overloads are declared swapped here to get the same vtable layout.
    // Without this the host calls the wrong overload and crashes.
    virtual const BOOL GetTsStream(BYTE **ppDst, DWORD *pdwSize, DWORD *pdwRemain) = 0;
    virtual const BOOL GetTsStream(BYTE *pDst, DWORD *pdwSize, DWORD *pdwRemain) = 0;
#endif

    virtual void PurgeTsStream(void) = 0;

    virtual void Release(void) = 0;
};

extern "C" __declspec(dllexport) IBonDriver *CreateBonDriver(void);
