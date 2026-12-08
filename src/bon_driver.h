// SPDX-License-Identifier: MIT
// Copyright (c) 2026 waya0125
#pragma once

#include "IBonDriver2.h"
#include "device_select.h"
#include "ivdrm.h"
#include "led.h"
#include "saa7164.h"
#include "sonylj.h"
#include "winusb_dev.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <string>
#include <vector>

namespace gvmvphz {

class BonDriverGVMVPHZ : public IBonDriver2 {
public:
    explicit BonDriverGVMVPHZ(HMODULE hmodule);
    ~BonDriverGVMVPHZ();

    // IBonDriver2
    LPCTSTR GetTunerName(void) override;
    const BOOL IsTunerOpening(void) override;
    LPCTSTR EnumTuningSpace(const DWORD dwSpace) override;
    LPCTSTR EnumChannelName(const DWORD dwSpace, const DWORD dwChannel) override;
    const BOOL SetChannel(const DWORD dwSpace, const DWORD dwChannel) override;
    const DWORD GetCurSpace(void) override;
    const DWORD GetCurChannel(void) override;

    // IBonDriver
    const BOOL OpenTuner(void) override;
    void CloseTuner(void) override;
    const BOOL SetChannel(const BYTE bCh) override;
    const float GetSignalLevel(void) override;
    const DWORD WaitTsStream(const DWORD dwTimeOut = 0) override;
    const DWORD GetReadyCount(void) override;
    const BOOL GetTsStream(BYTE *pDst, DWORD *pdwSize, DWORD *pdwRemain) override;
    const BOOL GetTsStream(BYTE **ppDst, DWORD *pdwSize, DWORD *pdwRemain) override;
    void PurgeTsStream(void) override;
    void Release(void) override;

private:
    struct Config {
        int device_index = 0;      // >= 0: fixed index, -1: first free device
        size_t urb_count = 8;
        size_t urb_size = 32768;
        LedConfig led2;            // second LED (e.g. REC)
        LedConfig led;             // front LED (off unless LedMode/LedUnit/LedPin are set)
        bool led_from_ini = false;   // LedMode/Led2Mode given in the INI (otherwise the built-in HZ2 defaults)
        sonylj::Config hz3;          // GV-MVP/HZ3 tuner settings (Hz3DemodUnit / Hz3GpioUnit / Hz3TunerType)
    };

    enum class Model { HZ, HZ3 };

    void LoadIni();
    std::wstring ResolveFirmwarePath(Model model) const;
    std::vector<UsbDeviceInfo> EnumerateDevices() const; // HZ / HZ2 first, then HZ3
    // Tuner back end (Saigawa for HZ / HZ2, Sony SMT-LJ/MJ for HZ3)
    bool TunerReadLock(uint8_t *r80, uint8_t *rb0, bool *locked);
    bool TunerInit();
    bool TunerTune(uint32_t freq_hz, bool *locked);
    bool TunerSignalDb(float *db);
    bool OpenDeviceLocked(const std::wstring &path);
    bool InitOpenedDeviceLocked();
    void StopStreamLocked();
    void CloseTunerLocked();
    void OnRawChunk(const uint8_t *data, size_t len);
    void StartWorkerLocked();
    void StopWorkerLocked();
    void WorkerLoop();

    HMODULE hmodule_ = nullptr;
    Config cfg_;
    Model model_ = Model::HZ;
    std::unique_ptr<sonylj::Tuner> hz3_;
    size_t stream_urb_size_ = 32768; // cfg_.urb_size aligned to wMaxPacketSize
    std::mutex api_mu_;

    WinUsbDevice usb_;
    std::unique_ptr<saa7164::Client> client_;
    uint32_t session_id_ = 0;
    std::array<uint8_t, 16> session_key_{};
    ivdrm::WatchDog watchdog_;
    std::unique_ptr<ivdrm::TSDecryptor> decryptor_;
    bool is_open_ = false;
    bool streaming_ = false;
    DWORD cur_channel_ = 0; // 0..49 -> UHF 13..62

    // USB thread -> raw_queue_ -> worker (link decrypt) -> ts_queue_
    std::mutex raw_mu_;
    std::condition_variable raw_cv_;
    std::deque<std::vector<uint8_t>> raw_queue_;
    std::thread worker_;
    std::atomic<bool> worker_running_{false};
    std::mutex proc_mu_; // guards decryptor_ against Reset() from SetChannel
    LedController led_;
    LedController led2_;
    std::atomic<uint32_t> dropped_chunks_{0};

    std::mutex queue_mu_;
    std::condition_variable queue_cv_;
    std::deque<std::vector<uint8_t>> ts_queue_;
    std::vector<uint8_t> last_chunk_;

    std::wstring ch_name_buf_;
};

} // namespace gvmvphz
