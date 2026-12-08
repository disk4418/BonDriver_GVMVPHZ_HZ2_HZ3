// SPDX-License-Identifier: MIT
// Standard IBonDriver interface (compatible with TVTest / EDCB / BonDriver ecosystem)
#pragma once

#include <windows.h>

class IBonDriver {
public:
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
