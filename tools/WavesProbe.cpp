// Probe: enumerate the classes inside a single-file VST3 shell (WaveShell) with the
// bare VST3 SDK, bypassing JUCE. Diagnosis only — JUCE's findAllTypesForFile dies on
// WaveShell, so we need to know whether the shell can be enumerated at all and
// whether one of its classes can actually be instantiated.

#include <windows.h>
#include <objbase.h>
#include <objbase.h>

#include <atomic>
#include <cstdio>
#include <thread>
#include <string>

#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"

using namespace Steinberg;

namespace
{
    std::string cidToString (const char* cid16)
    {
        std::string out;
        char buf[8];

        for (int i = 0; i < 16; ++i)
        {
            std::snprintf (buf, sizeof (buf), "%02X", (unsigned char) cid16[i]);
            out += buf;
        }

        return out;
    }
}


namespace
{
    LONG WINAPI faultLogger (EXCEPTION_POINTERS* info)
    {
        const auto code = info->ExceptionRecord->ExceptionCode;
        const auto address = (void*) info->ExceptionRecord->ExceptionAddress;

        wchar_t module[MAX_PATH] = {};
        HMODULE mod = nullptr;
        GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                                | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR) address, &mod);

        if (mod != nullptr)
            GetModuleFileNameW (mod, module, MAX_PATH);

        std::printf ("FAULT code=0x%08lX at=%p module=%ls\n", (unsigned long) code, address,
                     module[0] != 0 ? module : L"(unknown)");
        std::fflush (stdout);
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

int wmain (int argc, wchar_t** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    AddVectoredExceptionHandler (1, faultLogger);
    const std::wstring path = argc > 1 ? argv[1]
        : L"C:\\Program Files\\Common Files\\VST3\\WaveShell1-VST3 17.1_x64.vst3";

    std::printf ("loading: %ls\n", path.c_str());

    const auto comResult = CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED);
    std::printf ("CoInitializeEx -> 0x%08X\n", (unsigned) comResult);

    HMODULE h = LoadLibraryW (path.c_str());

    if (h == nullptr)
    {
        std::printf ("LoadLibrary failed, err=%lu\n", GetLastError());
        return 2;
    }

    using GetFactoryProc = IPluginFactory* (*) ();

    auto getFactory = reinterpret_cast<GetFactoryProc> (GetProcAddress (h, "GetPluginFactory"));

    if (getFactory == nullptr)
    {
        std::printf ("no GetPluginFactory export\n");
        return 3;
    }

    using InitProc = bool (*) (void*);
    auto initDll = reinterpret_cast<InitProc> (GetProcAddress (h, "InitDll"));
    auto exitDll = reinterpret_cast<InitProc> (GetProcAddress (h, "ExitDll"));

    if (initDll != nullptr)
    {
        try
        {
            std::printf ("InitDll -> %d\n", (int) initDll (nullptr));
        }
        catch (const std::exception& e)
        {
            std::printf ("InitDll threw std::exception: %s\n", e.what());
        }
        catch (...)
        {
            std::printf ("InitDll threw an unknown C++ exception\n");
        }
    }
    else
    {
        std::printf ("InitDll: not exported\n");
    }

    std::printf ("calling GetPluginFactory on a worker thread while pumping messages...\n");
    IPluginFactory* factory = nullptr;
    std::atomic<bool> started { false }, finished { false };

    std::thread worker ([&]
    {
        started = true;
        try
        {
            factory = getFactory();
        }
        catch (const std::exception& e)
        {
            std::printf ("GetPluginFactory threw std::exception: %s\n", e.what());
        }
        catch (...)
        {
            std::printf ("GetPluginFactory threw an unknown C++ exception\n");
        }
        finished = true;
    });

    while (started && ! finished)
    {
        MSG msg {};
        while (PeekMessageW (&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage (&msg);
            DispatchMessageW (&msg);
        }
        Sleep (5);
    }

    if (worker.joinable())
        worker.join();
    std::printf ("GetPluginFactory returned %p\n", (void*) factory);

    if (factory == nullptr)
    {
        std::printf ("GetPluginFactory returned null\n");
        return 4;
    }

    PFactoryInfo finfo {};
    factory->getFactoryInfo (&finfo);
    std::printf ("vendor=%s\n", finfo.vendor);

    std::printf ("calling countClasses...\n");
    const int32 count = factory->countClasses();
    std::printf ("class count: %d\n", (int) count);
    std::fflush (stdout);

    for (int32 i = 0; i < count; ++i)
    {
        PClassInfo info {};

        if (factory->getClassInfo (i, &info) != kResultOk)
        {
            std::printf ("  [%d] getClassInfo failed\n", (int) i);
            continue;
        }

        std::printf ("  [%d] %-40s %-22s %s\n", (int) i, info.name, info.category,
                     cidToString (info.cid).c_str());
        std::fflush (stdout);
    }

    // Instantiate the first audio-effect class, to learn whether loading one of the
    // shell's plugins works at all (and whether it needs preparation to be usable).
    for (int32 i = 0; i < count; ++i)
    {
        PClassInfo info {};

        if (factory->getClassInfo (i, &info) != kResultOk)
            continue;

        if (std::string (info.category) != kVstAudioEffectClass)
            continue;

        std::printf ("instantiating [%d] %s ...\n", (int) i, info.name);
        std::fflush (stdout);

        FUnknown* unknown = nullptr;
        const auto r = factory->createInstance (info.cid, Vst::IComponent::iid, (void**) &unknown);

        if (r == kResultOk && unknown != nullptr)
        {
            Vst::IComponent* comp = nullptr;
            unknown->queryInterface (Vst::IComponent::iid, (void**) &comp);

            if (comp != nullptr)
            {
                const int32 numIn = comp->getBusCount (Vst::kAudio, Vst::kInput);
                Vst::BusInfo bus {};

                std::printf ("  ok: audio input buses=%d\n", (int) numIn);

                if (numIn > 0 && comp->getBusInfo (Vst::kAudio, Vst::kInput, 0, bus) == kResultOk)
                    std::printf ("  bus0 channels=%d\n", (int) bus.channelCount);

                comp->terminate();
                comp->release();
            }
            else
            {
                std::printf ("  component query failed\n");
            }

            unknown->release();
        }
        else
        {
            std::printf ("  createInstance failed: %d\n", (int) r);
        }

        break;
    }

    factory->release();

    if (exitDll != nullptr)
        exitDll (nullptr);

    std::printf ("done\n");
    return 0;
}