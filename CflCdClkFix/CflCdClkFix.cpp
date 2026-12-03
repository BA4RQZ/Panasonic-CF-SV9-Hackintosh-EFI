#include <IOKit/IOService.h>
#include <IOKit/IOLib.h>
#include <mach/mach_types.h>
#include <mach/vm_types.h>
#include <stdint.h>
#include <stddef.h>
#include <pexpert/pexpert.h>

// Exact Lilu 1.7.2 ABI (verified against Lilu.kext/Contents/MacOS/Lilu)
class KernelPatcher {
public:
    struct KextInfo {
        const char *id;
        const char * const *paths;
        size_t pathNum;
        uint64_t flags;
        size_t loadIndex;
    };

    struct LookupPatch {
        KextInfo *kext;
        const uint8_t *find;
        const uint8_t *repl;
        size_t size;
        size_t count;
    };

    enum class Error : int {
        NoError = 0
    };

    void applyLookupPatch(const LookupPatch *patch);
    Error getError();
    void clearError();
};

class LiluAPI {
public:
    using t_kextLoaded = void (*)(void *user, KernelPatcher &patcher, size_t index, mach_vm_address_t address, size_t size);
    int requestAccess(size_t version, bool check);
    int releaseAccess();
    int onKextLoad(KernelPatcher::KextInfo *infos, size_t num, t_kextLoaded callback, void *user);
};

extern LiluAPI lilu;

static const char * const kCflFbPaths[] = {
    "/System/Library/Extensions/AppleIntelCFLGraphicsFramebuffer.kext/Contents/MacOS/AppleIntelCFLGraphicsFramebuffer"
};

static KernelPatcher::KextInfo kCflFbInfo = {
    "com.apple.driver.AppleIntelCFLGraphicsFramebuffer",
    kCflFbPaths,
    1,
    0,
    0
};

// Patch 1: AppleIntelFramebufferController::start() @ 0x146e4388
// Set target fCDClk = 0x0c000544 (675 MHz) instead of GOP 0x080002a1 (337.5 MHz).
static const uint8_t kFindStartCdClk[24] = {
    0x8b, 0x80, 0x00, 0x60, 0x04, 0x00, 0xeb, 0x09,
    0x48, 0xff, 0x05, 0xd1, 0x39, 0x0a, 0x00, 0x31,
    0xc0, 0x41, 0x89, 0x87, 0x40, 0x2d, 0x00, 0x00
};
static const uint8_t kReplStartCdClk[24] = {
    0xb8, 0x44, 0x05, 0x00, 0x0c, 0x90, 0xeb, 0x09,
    0x48, 0xff, 0x05, 0xd1, 0x39, 0x0a, 0x00, 0x31,
    0xc0, 0x41, 0x89, 0x87, 0x40, 0x2d, 0x00, 0x00
};

// Patch 2: AppleIntelFramebufferController::paramsFbCompare() @ 0x14702b79
// Bypass SupportDynamicCDClk==0 early return so FB0 triggers Complete Modeset to raise CDCLK.
static const uint8_t kFindParamsFbCompare[13] = {
    0x80, 0xbf, 0x2c, 0x39, 0x00, 0x00, 0x00,
    0x0f, 0x84, 0xca, 0xfd, 0xff, 0xff
};
static const uint8_t kReplParamsFbCompare[13] = {
    0x80, 0xbf, 0x2c, 0x39, 0x00, 0x00, 0x00,
    0x90, 0x90, 0x90, 0x90, 0x90, 0x90
};

// Patch 3: AppleIntelFramebufferController::EnableClocks() @ 0x146fc787
// Bypass SupportDynamicCDClk==0 early return inside EnableClocks.
static const uint8_t kFindEnableClocksDyn[14] = {
    0x41, 0x80, 0xbe, 0x2c, 0x39, 0x00, 0x00, 0x00,
    0x0f, 0x84, 0xbf, 0x00, 0x00, 0x00
};
static const uint8_t kReplEnableClocksDyn[14] = {
    0x41, 0x80, 0xbe, 0x2c, 0x39, 0x00, 0x00, 0x00,
    0x90, 0x90, 0x90, 0x90, 0x90, 0x90
};

// Patch 4: AppleIntelFramebufferController::EnableClocks() @ 0x146fc7b2
// Jump directly over fNeedCDClkUpdate / fPSR checks to (fCDClk & 0x7FF) > (HW_CDCLK & 0x7FF).
static const uint8_t kFindEnableClocksPsr[14] = {
    0x41, 0x80, 0xbe, 0x44, 0x2d, 0x00, 0x00, 0x00,
    0x0f, 0x84, 0x94, 0x00, 0x00, 0x00
};
static const uint8_t kReplEnableClocksPsr[14] = {
    0x41, 0x80, 0xbe, 0x44, 0x2d, 0x00, 0x00, 0x00,
    0xeb, 0x39, 0x90, 0x90, 0x90, 0x90
};

// Patch 5: AppleIntelFramebufferController::LinkTraining() @ 0x146b999e
// Original: movzbl 0xa015(%rbx), %eax; andl $1, %eax; movl %eax, -0x40(%rbp)
//   (Enables eDP Alternate Scrambler Reset 0xFFFE on external DDI-B DP->VGA chips like RTD2166
//    whose DPCD[0x0D] advertises ASR, even though Intel Gen9.5 DP_TP_CTL_B lacks HW ASR!)
// Replaced: movq -0x70(%rbp), %rax; movl 0x28(%rax), %eax; andl $1, %eax; movl %eax, -0x40(%rbp)
//   (fPortType: 3=eDP -> 1, 2=external DP -> 0; keeps ASR on internal eDP, disables on external DP/VGA!)
static const uint8_t kFindLinkTrainingAsr[13] = {
    0x0f, 0xb6, 0x83, 0x15, 0xa0, 0x00, 0x00,
    0x83, 0xe0, 0x01,
    0x89, 0x45, 0xc0
};
static const uint8_t kReplLinkTrainingAsr[13] = {
    0x48, 0x8b, 0x45, 0x90,
    0x8b, 0x40, 0x28,
    0x83, 0xe0, 0x01,
    0x89, 0x45, 0xc0
};

static bool gPatched = false;
static bool gStartSuccess = false;

static bool applyOne(KernelPatcher &patcher, const char *name, const uint8_t *find, const uint8_t *repl, size_t sz) {
    const KernelPatcher::LookupPatch p = { &kCflFbInfo, find, repl, sz, 1 };
    patcher.applyLookupPatch(&p);
    int err = static_cast<int>(patcher.getError());
    if (err != 0) {
        IOLog("CflCdClkFix: %s failed (%d)\n", name, err);
        patcher.clearError();
        return false;
    }
    return true;
}

static void onCflFbLoaded(void *user, KernelPatcher &patcher, size_t index, mach_vm_address_t address, size_t size) {
    (void)user;
    (void)address;
    (void)size;
    if (gPatched || index != kCflFbInfo.loadIndex) {
        return;
    }

    if (!applyOne(patcher, "start_fCDClk", kFindStartCdClk, kReplStartCdClk, sizeof(kFindStartCdClk))) return;
    if (!applyOne(patcher, "paramsFbCompare_dyn", kFindParamsFbCompare, kReplParamsFbCompare, sizeof(kFindParamsFbCompare))) return;
    if (!applyOne(patcher, "EnableClocks_dyn", kFindEnableClocksDyn, kReplEnableClocksDyn, sizeof(kFindEnableClocksDyn))) return;
    if (!applyOne(patcher, "EnableClocks_psr", kFindEnableClocksPsr, kReplEnableClocksPsr, sizeof(kFindEnableClocksPsr))) return;
    if (!applyOne(patcher, "LinkTraining_asr", kFindLinkTrainingAsr, kReplLinkTrainingAsr, sizeof(kFindLinkTrainingAsr))) return;

    gPatched = true;
    IOLog("CflCdClkFix: all 5 CFL CDCLK + ExtDP-ASR patches applied!\n");
}

class EXPORT CflCdClkFix : public IOService {
    OSDeclareDefaultStructors(CflCdClkFix)
public:
    bool start(IOService *provider) override;
};

OSDefineMetaClassAndStructors(CflCdClkFix, IOService)

bool CflCdClkFix::start(IOService *provider) {
    if (!IOService::start(provider)) {
        return false;
    }
    return gStartSuccess;
}

extern "C" {
static kern_return_t CflCdClkFix_start(kmod_info_t *ki, void *d) {
    (void)ki;
    (void)d;
    int disable = 0;
    if (PE_parse_boot_argn("-nocdclkfix", &disable, sizeof(disable))) {
        IOLog("CflCdClkFix: disabled via -nocdclkfix\n");
        return KERN_SUCCESS;
    }

    int err = lilu.requestAccess(1, false);
    if (err != 0) {
        IOLog("CflCdClkFix: lilu.requestAccess failed (%d)\n", err);
        return KERN_SUCCESS;
    }

    int kerr = lilu.onKextLoad(&kCflFbInfo, 1, onCflFbLoaded, nullptr);
    lilu.releaseAccess();
    if (kerr == 0) {
        gStartSuccess = true;
    }
    IOLog("CflCdClkFix: registered with Lilu (onKextLoad=%d)\n", kerr);
    return KERN_SUCCESS;
}

static kern_return_t CflCdClkFix_stop(kmod_info_t *ki, void *d) {
    (void)ki;
    (void)d;
    return KERN_FAILURE;
}

extern kern_return_t _start(kmod_info_t *ki, void *data);
extern kern_return_t _stop(kmod_info_t *ki, void *data);

__private_extern__ kmod_start_func_t *_realmain = CflCdClkFix_start;
__private_extern__ kmod_stop_func_t *_antimain = CflCdClkFix_stop;
__private_extern__ int _kext_apple_cc = __APPLE_CC__;

__attribute__((visibility("default")))
kmod_info_t kmod_info = {
    0,
    KMOD_INFO_VERSION,
    0,
    "com.local.CflCdClkFix",
    "1.1.0",
    -1,
    0,
    0,
    0,
    0,
    _start,
    _stop
};
}
