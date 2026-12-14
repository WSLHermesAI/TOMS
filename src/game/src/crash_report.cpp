// crash_report.cpp -- the call stack of a crash (crash_report.h)
#include "crash_report.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <crtdbg.h>
#include <cstdlib>
#pragma comment(lib, "dbghelp.lib")

namespace toms {

namespace {

// one line to stderr and to the crash file
void f_Line(FILE* l_pFile, const char* l_pszLine) {
    std::fprintf(stderr, "%s\n", l_pszLine);
    if (l_pFile) std::fprintf(l_pFile, "%s\n", l_pszLine);
}

LONG WINAPI f_OnCrash(EXCEPTION_POINTERS* l_pEx) {
    static volatile LONG g_lOnce = 0;
    if (InterlockedExchange(&g_lOnce, 1) != 0) return EXCEPTION_CONTINUE_SEARCH;   // (a crash inside the report)
    std::error_code l_oEc;
    std::filesystem::create_directories("log", l_oEc);   // name-ok (the log folder beside the game's working folder)
    FILE* l_pFile = nullptr;
    fopen_s(&l_pFile, "log/crash.log", "a");   // name-ok (the crash report's file)
    char l_pszBuf[1024];
    const std::time_t l_tNow = std::time(nullptr);
    std::tm l_oTm{};
    localtime_s(&l_oTm, &l_tNow);
    char l_pszT[32];
    std::strftime(l_pszT, sizeof l_pszT, "%Y-%m-%d %H:%M:%S", &l_oTm);
    const EXCEPTION_RECORD* l_pRec = l_pEx->ExceptionRecord;
    std::snprintf(l_pszBuf, sizeof l_pszBuf, "[crash] %s: exception 0x%08lX at %p (thread %lu)", l_pszT, l_pRec->ExceptionCode,
                  l_pRec->ExceptionAddress, GetCurrentThreadId());
    f_Line(l_pFile, l_pszBuf);
    if (l_pRec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && l_pRec->NumberParameters >= 2) {
        std::snprintf(l_pszBuf, sizeof l_pszBuf, "[crash] %s address %p", l_pRec->ExceptionInformation[0] == 1 ? "writing" : "reading",
                      (void*)l_pRec->ExceptionInformation[1]);
        f_Line(l_pFile, l_pszBuf);
    }
    const HANDLE l_hProcess = GetCurrentProcess();
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
    SymInitialize(l_hProcess, nullptr, TRUE);   // the exe's folder: its .pdb
    CONTEXT l_oCtx = *l_pEx->ContextRecord;
    STACKFRAME_EX l_oFrame{};
    l_oFrame.StackFrameSize = sizeof l_oFrame;
#if defined(_M_X64)
    const DWORD l_uMachine = IMAGE_FILE_MACHINE_AMD64;
    l_oFrame.AddrPC.Offset = l_oCtx.Rip;
    l_oFrame.AddrFrame.Offset = l_oCtx.Rbp;
    l_oFrame.AddrStack.Offset = l_oCtx.Rsp;
#elif defined(_M_ARM64)
    const DWORD l_uMachine = IMAGE_FILE_MACHINE_ARM64;
    l_oFrame.AddrPC.Offset = l_oCtx.Pc;
    l_oFrame.AddrFrame.Offset = l_oCtx.Fp;
    l_oFrame.AddrStack.Offset = l_oCtx.Sp;
#else
    const DWORD l_uMachine = IMAGE_FILE_MACHINE_I386;
    l_oFrame.AddrPC.Offset = l_oCtx.Eip;
    l_oFrame.AddrFrame.Offset = l_oCtx.Ebp;
    l_oFrame.AddrStack.Offset = l_oCtx.Esp;
#endif
    l_oFrame.AddrPC.Mode = l_oFrame.AddrFrame.Mode = l_oFrame.AddrStack.Mode = AddrModeFlat;
    alignas(SYMBOL_INFO) char l_arrSym[sizeof(SYMBOL_INFO) + 512];
    for (int l_iN = 0; l_iN < 64; l_iN++) {   // (StackWalkEx: a function the compiler inlined is its own frame, with its own line)
        if (!StackWalkEx(l_uMachine, l_hProcess, GetCurrentThread(), &l_oFrame, &l_oCtx, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr,
                         SYM_STKWALK_DEFAULT))
            break;
        const DWORD64 l_u64Pc = l_oFrame.AddrPC.Offset;
        if (l_u64Pc == 0) break;
        SYMBOL_INFO* l_pSym = reinterpret_cast<SYMBOL_INFO*>(l_arrSym);
        l_pSym->SizeOfStruct = sizeof(SYMBOL_INFO);
        l_pSym->MaxNameLen = 511;
        DWORD64 l_u64Off = 0;
        const char* l_pszName = SymFromInlineContext(l_hProcess, l_u64Pc, l_oFrame.InlineFrameContext, &l_u64Off, l_pSym) ? l_pSym->Name : "?";
        IMAGEHLP_LINE64 l_oLine{};
        l_oLine.SizeOfStruct = sizeof l_oLine;
        DWORD l_uCol = 0;
        char l_pszModule[MAX_PATH] = "?";
        const DWORD64 l_u64Base = SymGetModuleBase64(l_hProcess, l_u64Pc);
        if (l_u64Base) GetModuleFileNameA((HMODULE)l_u64Base, l_pszModule, MAX_PATH);
        const char* l_pszModName = std::strrchr(l_pszModule, '\\') ? std::strrchr(l_pszModule, '\\') + 1 : l_pszModule;
        if (SymGetLineFromInlineContext(l_hProcess, l_u64Pc, l_oFrame.InlineFrameContext, 0, &l_uCol, &l_oLine))
            std::snprintf(l_pszBuf, sizeof l_pszBuf, "[crash] #%02d %s!%s  %s:%lu  (+0x%llx)", l_iN, l_pszModName, l_pszName, l_oLine.FileName, l_oLine.LineNumber,
                          (unsigned long long)(l_u64Pc - l_u64Base));
        else
            std::snprintf(l_pszBuf, sizeof l_pszBuf, "[crash] #%02d %s!%s +0x%llx", l_iN, l_pszModName, l_pszName, (unsigned long long)l_u64Off);
        f_Line(l_pFile, l_pszBuf);
    }
    SymCleanup(l_hProcess);
    std::fflush(stderr);
    if (l_pFile) std::fclose(l_pFile);
    return EXCEPTION_CONTINUE_SEARCH;   // then Windows ends the program as before
}

}  // namespace

void f_CrashReportInstall(bool l_bQuietAsserts) {
    SetUnhandledExceptionFilter(f_OnCrash);
    if (!l_bQuietAsserts) return;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // (no Windows "stopped working" box either)
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#ifdef _DEBUG
    for (int l_iKind : {_CRT_ASSERT, _CRT_ERROR}) {
        _CrtSetReportMode(l_iKind, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
        _CrtSetReportFile(l_iKind, _CRTDBG_FILE_STDERR);
    }
#endif
}

} // namespace toms

#else

namespace toms {
void f_CrashReportInstall(bool) {}
} // namespace toms

#endif
