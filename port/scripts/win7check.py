"""Static Windows 7 SP1 compatibility checker for PE files.
Static imports of APIs/DLLs absent on Win7 => ERROR (load failure / popup).
Delay imports => WARN (fail only if the code path is reached)."""
import sys, os, pefile

MISSING_DLLS = {
    "API-MS-WIN-CORE-SYNCH-L1-2-0.DLL", "API-MS-WIN-CORE-WINRT-L1-1-0.DLL", "API-MS-WIN-CORE-WINRT-STRING-L1-1-0.DLL",
    "API-MS-WIN-CORE-WINRT-ERROR-L1-1-0.DLL", "API-MS-WIN-CORE-PATH-L1-1-0.DLL", "API-MS-WIN-SHCORE-SCALING-L1-1-1.DLL",
    "API-MS-WIN-CORE-REALTIME-L1-1-1.DLL", "API-MS-WIN-CORE-HANDLE-L1-1-0.DLL", "API-MS-WIN-POWER-BASE-L1-1-0.DLL",
    "SHCORE.DLL", "DCOMP.DLL", "D3D12.DLL", "WINDOWS.STORAGE.DLL", "API-MS-WIN-CORE-COM-L1-1-0.DLL",
    "API-MS-WIN-CORE-PROCESSTHREADS-L1-1-3.DLL", "API-MS-WIN-CORE-MEMORY-L1-1-3.DLL",
}
MISSING_FUNCS = {
    "GetSystemTimePreciseAsFileTime", "CreateFile2", "GetTempPath2W", "GetTempPath2A", "SetThreadDescription",
    "GetThreadDescription", "VirtualAlloc2", "MapViewOfFile3", "MapViewOfFileNuma2", "PrefetchVirtualMemory",
    "DiscardVirtualMemory", "OfferVirtualMemory", "ReclaimVirtualMemory", "CreatePseudoConsole", "ResizePseudoConsole",
    "ClosePseudoConsole", "GetCurrentThreadStackLimits", "GetOverlappedResultEx", "CompareObjectHandles",
    "GetSystemCpuSetInformation", "SetThreadSelectedCpuSets", "GetProcessMitigationPolicy", "SetProcessMitigationPolicy",
    "GetFirmwareType", "GetPackageFamilyName", "GetCurrentPackageId", "GetCurrentPackageFullName",
    "AppPolicyGetProcessTerminationMethod", "CreateFileMappingFromApp", "QueryUnbiasedInterruptTimePrecise",
    "GetProcessInformation", "SetProcessInformation", "GetThreadInformation", "SetThreadInformation",
    "InitializeSynchronizationBarrier", "EnterSynchronizationBarrier", "DeleteSynchronizationBarrier",
    "WaitOnAddress", "WakeByAddressAll", "WakeByAddressSingle", "ProcessPrng", "GetDpiForMonitor",
    "SetProcessDpiAwareness", "GetDpiForWindow", "GetDpiForSystem", "SetThreadDpiAwarenessContext",
    "GetSystemMetricsForDpi", "AdjustWindowRectExForDpi", "EnableNonClientDpiScaling", "GetSystemTimeAdjustmentPrecise",
    "RoInitialize", "RoGetActivationFactory", "WindowsCreateString", "GetCurrentProcessorNumberEx_",
    "CreateRemoteThreadEx_", "SetCoalescableTimer", "RtlWaitOnAddress", "RtlWakeAddressAll", "RtlWakeAddressSingle",
}
SOFT = {"AddDllDirectory", "SetDefaultDllDirectories", "RemoveDllDirectory"}  # need KB2533623

def check(path):
    try:
        pe = pefile.PE(path, fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"], pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT"]])
    except Exception as e:
        return None
    errors, warns = [], []
    for attr, bucket in (("DIRECTORY_ENTRY_IMPORT", errors), ("DIRECTORY_ENTRY_DELAY_IMPORT", warns)):
        for e in getattr(pe, attr, []):
            dll = e.dll.decode(errors="replace")
            if dll.lower() == "win7compat.dll":
                continue
            if dll.upper() in MISSING_DLLS:
                bucket.append(f"{dll} (DLL missing on Win7)")
                continue
            for i in e.imports:
                n = i.name.decode() if i.name else None
                if n in MISSING_FUNCS:
                    bucket.append(f"{dll}!{n}")
                elif n in SOFT and bucket is errors:
                    warns.append(f"{dll}!{n} (needs KB2533623)")
    return {"subsys": f"{pe.OPTIONAL_HEADER.MajorSubsystemVersion}.{pe.OPTIONAL_HEADER.MinorSubsystemVersion}", "errors": errors, "warns": warns}

def main(paths):
    bad = 0
    for root in paths:
        files = [root] if os.path.isfile(root) else [os.path.join(d, f) for d, _, fs in os.walk(root) for f in fs]
        for f in files:
            if not f.lower().endswith((".exe", ".dll", ".node")):
                continue
            r = check(f)
            if r is None:
                continue
            status = "FAIL" if r["errors"] else ("warn" if r["warns"] else "ok")
            if r["errors"]:
                bad += 1
            if status != "ok" or "-v" in sys.argv:
                print(f"[{status}] {f} subsys={r['subsys']}")
                for x in r["errors"]: print("    ERROR", x)
                for x in r["warns"][:6]: print("    warn ", x)
    print(f"== {bad} file(s) with hard Win7 incompatibilities")
    return bad

if __name__ == "__main__":
    sys.exit(1 if main([a for a in sys.argv[1:] if a != "-v"]) else 0)
