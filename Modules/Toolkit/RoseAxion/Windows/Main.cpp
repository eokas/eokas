#include "../App.h"
#include "../Theme.h"
#include "../UiKit.h"

#include "Base/IO.h"
#include "Base/Time.h"
#include "Base/Timer.h"
#include "Native/NativeDialogs.h"
#include "Native/NativeWindow.h"
#include "Rose/RoseLibrary.h"
#include "Render/Camera.h"
#include "Render/Renderer.h"
#include "Render/Space.h"
#include "UI/Core/UIFont.h"
#include "UI/Core/UIWindow.h"

#include <sdkddkver.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include <dbghelp.h>
#include <cstdio>
#include <exception>
#include <map>
#include <memory>
#include <string>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "shell32.lib")

static void writeCrashText(HANDLE file, const char* text)
{
    if (file == INVALID_HANDLE_VALUE || text == nullptr)
    {
        return;
    }
    DWORD written = 0;
    WriteFile(file, text, static_cast<DWORD>(lstrlenA(text)), &written, nullptr);
}

static bool appendCrashFileName(char* dir, DWORD size)
{
    DWORD len = lstrlenA(dir);
    if (len == 0 || len + 20 >= size)
    {
        return false;
    }
    if (dir[len - 1] != '\\' && dir[len - 1] != '/')
    {
        dir[len] = '\\';
        dir[len + 1] = 0;
        ++len;
    }
    lstrcpynA(dir + len, "roseaxion-crash.txt", size - len);
    return true;
}

static void fillCrashLogPath(char* out, DWORD size)
{
    if (out == nullptr || size == 0)
    {
        return;
    }
    out[0] = 0;
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (n > 0 && n < MAX_PATH)
    {
        char* last = nullptr;
        for (char* p = path; *p != 0; ++p)
        {
            if (*p == '\\' || *p == '/')
            {
                last = p;
            }
        }
        if (last != nullptr)
        {
            last[1] = 0;
            if (appendCrashFileName(path, MAX_PATH))
            {
                lstrcpynA(out, path, size);
                return;
            }
        }
    }
    DWORD temp = GetTempPathA(MAX_PATH, path);
    if (temp > 0 && temp < MAX_PATH && appendCrashFileName(path, MAX_PATH))
    {
        lstrcpynA(out, path, size);
    }
}

static LONG WINAPI roseAxionCrashFilter(EXCEPTION_POINTERS* info)
{
    char crashPath[MAX_PATH] = {};
    fillCrashLogPath(crashPath, MAX_PATH);
    HANDLE file = INVALID_HANDLE_VALUE;
    if (crashPath[0] != 0)
    {
        file = CreateFileA(
            crashPath,
            GENERIC_WRITE,
            FILE_SHARE_READ,
            nullptr,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr);
    }
    char line[1024];
    snprintf(
        line,
        sizeof(line),
        "code=%08lX addr=%p\r\n",
        info != nullptr && info->ExceptionRecord != nullptr ? info->ExceptionRecord->ExceptionCode : 0,
        info != nullptr && info->ExceptionRecord != nullptr ? info->ExceptionRecord->ExceptionAddress : nullptr);
    writeCrashText(file, line);
    if (info != nullptr && info->ContextRecord != nullptr)
    {
        HANDLE process = GetCurrentProcess();
        HANDLE thread = GetCurrentThread();
        SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
        if (SymInitialize(process, nullptr, TRUE))
        {
            CONTEXT context = *info->ContextRecord;
            STACKFRAME64 frame = {};
            frame.AddrPC.Offset = context.Rip;
            frame.AddrPC.Mode = AddrModeFlat;
            frame.AddrFrame.Offset = context.Rbp;
            frame.AddrFrame.Mode = AddrModeFlat;
            frame.AddrStack.Offset = context.Rsp;
            frame.AddrStack.Mode = AddrModeFlat;
            for (int i = 0; i < 48; ++i)
            {
                if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, process, thread, &frame, &context, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr))
                {
                    break;
                }
                if (frame.AddrPC.Offset == 0)
                {
                    break;
                }
                char symbolBuffer[sizeof(SYMBOL_INFO) + 256] = {};
                auto* symbol = reinterpret_cast<SYMBOL_INFO*>(symbolBuffer);
                symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
                symbol->MaxNameLen = 255;
                DWORD64 displacement = 0;
                if (SymFromAddr(process, frame.AddrPC.Offset, &displacement, symbol))
                {
                    IMAGEHLP_LINE64 source = {};
                    source.SizeOfStruct = sizeof(source);
                    DWORD lineDisplacement = 0;
                    if (SymGetLineFromAddr64(process, frame.AddrPC.Offset, &lineDisplacement, &source))
                    {
                        snprintf(line, sizeof(line), "%s + 0x%llX\r\n  %s:%lu\r\n", symbol->Name, static_cast<unsigned long long>(displacement), source.FileName, source.LineNumber);
                    }
                    else
                    {
                        snprintf(line, sizeof(line), "%s + 0x%llX\r\n", symbol->Name, static_cast<unsigned long long>(displacement));
                    }
                }
                else
                {
                    snprintf(line, sizeof(line), "%p\r\n", reinterpret_cast<void*>(frame.AddrPC.Offset));
                }
                writeCrashText(file, line);
            }
            SymCleanup(process);
        }
    }
    if (file != INVALID_HANDLE_VALUE)
    {
        CloseHandle(file);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

namespace {

    eokas::String fromWide(const wchar_t* text)
    {
        if (text == nullptr || text[0] == L'\0')
        {
            return eokas::String::empty;
        }
        eokas::MBString utf8 = eokas::String::unicodeToUtf8(eokas::WCString(text), false);
        return eokas::String(utf8.c_str());
    }

    eokas::WCString toWide(const eokas::String& text)
    {
        return eokas::String::utf8ToUnicode(eokas::MBString(text.cstr(), text.length()), false);
    }

    void releaseMouseCapture()
    {
        if (GetCapture() != nullptr)
        {
            ReleaseCapture();
        }
    }

    eokas::String pickOpen(HWND owner)
    {
        releaseMouseCapture();
        eokas::String path;
        std::map<eokas::String, eokas::String> filters;
        filters["Rose Binary (*.rose)"] = "*.rose";
        filters["Rose Source (*.roset)"] = "*.roset";
        filters["All Files"] = "*.*";
        if (!eokas::NativeDialogs::openFileDialog(path, filters, owner))
        {
            return eokas::String::empty;
        }
        return path;
    }

    eokas::String pickSave(HWND owner, const eokas::String& suggested)
    {
        releaseMouseCapture();
        wchar_t buffer[MAX_PATH] = {};
        eokas::WCString wide = toWide(suggested);
        if (!wide.empty())
        {
            wcsncpy_s(buffer, wide.c_str(), _TRUNCATE);
        }
        const bool wantText = eokas::File::fileExtension(suggested) == eokas::RoseLibrary::sourceFileExt;
        static const wchar_t kSaveFilter[] =
            L"Rose Binary (*.rose)\0*.rose\0Rose Source (*.roset)\0*.roset\0\0";
        OPENFILENAMEW dialog = {};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = owner;
        dialog.lpstrFilter = kSaveFilter;
        dialog.lpstrFile = buffer;
        dialog.nMaxFile = MAX_PATH;
        dialog.nFilterIndex = wantText ? 2u : 1u;
        dialog.Flags = OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_NOCHANGEDIR;
        dialog.lpstrDefExt = wantText ? L"roset" : L"rose";
        if (!GetSaveFileNameW(&dialog))
        {
            return eokas::String::empty;
        }
        eokas::String path = fromWide(buffer);
        const bool selectedText = dialog.nFilterIndex == 2;
        const eokas::String& targetExt = selectedText ? eokas::RoseLibrary::sourceFileExt : eokas::RoseLibrary::binaryFileExt;
        if (eokas::File::fileExtension(path) != targetExt)
        {
            path = eokas::File::combinePath(
                eokas::File::basePath(path),
                eokas::File::fileNameWithoutExtension(path) + targetExt);
        }
        return path;
    }

    void writeClipboard(const eokas::String& value)
    {
        if (!OpenClipboard(nullptr))
        {
            return;
        }
        EmptyClipboard();
        eokas::WCString wide = toWide(value);
        size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (mem != nullptr)
        {
            void* ptr = GlobalLock(mem);
            if (ptr != nullptr)
            {
                memcpy(ptr, wide.c_str(), bytes);
                GlobalUnlock(mem);
                SetClipboardData(CF_UNICODETEXT, mem);
            }
            else
            {
                GlobalFree(mem);
            }
        }
        CloseClipboard();
    }

    eokas::String readClipboard()
    {
        eokas::String result;
        if (!OpenClipboard(nullptr))
        {
            return result;
        }
        HANDLE mem = GetClipboardData(CF_UNICODETEXT);
        if (mem != nullptr)
        {
            const wchar_t* ptr = static_cast<const wchar_t*>(GlobalLock(mem));
            if (ptr != nullptr)
            {
                result = fromWide(ptr);
                GlobalUnlock(mem);
            }
        }
        CloseClipboard();
        return result;
    }

    void openExternal(const eokas::String& url)
    {
        eokas::WCString wide = toWide(url);
        ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    eokas::String pickAnyFile(HWND owner)
    {
        releaseMouseCapture();
        eokas::String path;
        std::map<eokas::String, eokas::String> filters;
        filters["All Files"] = "*.*";
        if (!eokas::NativeDialogs::openFileDialog(path, filters, owner))
        {
            return eokas::String::empty;
        }
        return path;
    }

    eokas::String pickAnyFolder(HWND owner, const eokas::String& suggested)
    {
        releaseMouseCapture();
        eokas::String path;
        if (!eokas::NativeDialogs::openFolderDialog(path, suggested, owner))
        {
            return eokas::String::empty;
        }
        return path;
    }

    bool ctrlDown()
    {
        return (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    }

    eokas::String pickFirstExistingPath(const char* const* paths, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
        {
            if (eokas::File::exists(paths[i]))
            {
                return paths[i];
            }
        }
        return eokas::String::empty;
    }

    eokas::String findFont()
    {
        static const char* paths[] = {
            "C:/Windows/Fonts/msyh.ttc",
            "C:/Windows/Fonts/msyh.ttf",
            "C:/Windows/Fonts/simhei.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
        };
        return pickFirstExistingPath(paths, sizeof(paths) / sizeof(paths[0]));
    }

    eokas::String findCjkFallback(const eokas::String& primary)
    {
        static const char* paths[] = {
            "C:/Windows/Fonts/msyh.ttc",
            "C:/Windows/Fonts/msyh.ttf",
            "C:/Windows/Fonts/simsun.ttc",
            "C:/Windows/Fonts/simhei.ttf",
        };
        for (const char* path : paths)
        {
            if (primary == path)
            {
                continue;
            }
            if (eokas::File::exists(path))
            {
                return path;
            }
        }
        return eokas::String::empty;
    }

    void syncNativeCaption(eokas::NativeWindow& window)
    {
        const eokas::RoseAxion::RoseTheme& t = eokas::RoseAxion::theme();
        window.setCaptionColors(t.bar, t.ink, !t.light);
    }

    class Host
    {
    public:
        bool init()
        {
            const float logicalWidth = 1280.0f;
            const float logicalHeight = 800.0f;
            if (!mNative.create(eokas::String("RoseAxion"), logicalWidth, logicalHeight))
            {
                return false;
            }
            HWND hwnd = static_cast<HWND>(mNative.handle());
            UINT dpi = GetDpiForWindow(hwnd);
            if (dpi == 0)
            {
                dpi = 96;
            }
            mScale = static_cast<float>(dpi) / 96.0f;
            mNative.setClientSize(logicalWidth * mScale, logicalHeight * mScale);
            mNative.center();
            eokas::Vector2 client = mNative.clientSize();
            mWidth = client.x >= 1.0f ? client.x : logicalWidth * mScale;
            mHeight = client.y >= 1.0f ? client.y : logicalHeight * mScale;

            mRenderer.create();
            mSurface = mRenderer.attach(hwnd, static_cast<uint32_t>(mWidth), static_cast<uint32_t>(mHeight));
            mWindow.init(static_cast<uint32_t>(mWidth), static_cast<uint32_t>(mHeight));

            mFontPath = findFont();
            if (mFontPath.isEmpty())
            {
                return false;
            }
            mFont = std::make_unique<eokas::UIFont>();
            const uint32_t bodyPx = static_cast<uint32_t>(eokas::RoseAxion::kBodyPx * mScale + 0.5f);
            if (!mFont->open(mFontPath.cstr(), bodyPx))
            {
                return false;
            }
            eokas::String cjkFallback = findCjkFallback(mFontPath);
            if (!cjkFallback.isEmpty())
            {
                mFont->attachFallback(cjkFallback.cstr());
            }
            eokas::RoseAxion::warmupRoseAxionFont(*mFont, mScale);
            eokas::UIFont::bind(mFontPath, mFont.get());
            this->uploadFont();

            eokas::RoseAxion::AxionHost host;
            host.pickOpenPath = [hwnd]() { return pickOpen(hwnd); };
            host.pickSavePath = [hwnd](const eokas::String& suggested) { return pickSave(hwnd, suggested); };
            host.writeClipboard = [](const eokas::String& value) { writeClipboard(value); };
            host.readClipboard = []() { return readClipboard(); };
            host.openExternal = [](const eokas::String& url) { openExternal(url); };
            host.pickFilePath = [hwnd](const eokas::String&) { return pickAnyFile(hwnd); };
            host.pickFolderPath = [hwnd](const eokas::String& suggested) { return pickAnyFolder(hwnd, suggested); };
            host.ctrlDown = []() { return ctrlDown(); };
            host.setTitle = [this](const eokas::String& title) { mNative.setTitle(title); };
            host.requestQuit = [this]() { mNative.close(); };
            mApp.attach(mWindow, host, mFontPath, mScale);
            mApp.resize(mWidth, mHeight);

            auto camera = std::make_shared<eokas::Camera>();
            camera->viewport.left = 0.0f;
            camera->viewport.top = 0.0f;
            camera->viewport.right = mWidth;
            camera->viewport.bottom = mHeight;
            camera->viewport.front = 0.0f;
            camera->viewport.back = 1.0f;
            mCamera = camera;
            mSpace.clearColor = eokas::RoseAxion::theme().voidBg;
            mSpace.add(camera);
            mSpace.activeCamera = camera;
            mSpace.add(mWindow.primitive());
            this->bindInput();
            syncNativeCaption(mNative);
            mCaptionTheme = eokas::RoseAxion::themeId();
            mApp.tick();
            mWindow.tick(0.0f);
            this->uploadFont();
            mNative.show();
            return true;
        }

        void quit()
        {
            mRenderer.detach(mSurface);
            mSurface.reset();
            mWindow.quit();
            mFont.reset();
            mNative.destroy();
        }

        bool isOpen() const
        {
            return mRunning && mNative.isOpen();
        }

        void pump()
        {
            mNative.pumpMessages();
        }

        void tick(float delta)
        {
            if (!mRunning)
            {
                return;
            }
            mApp.tick();
            mSpace.clearColor = eokas::RoseAxion::theme().voidBg;
            const eokas::RoseAxion::RoseThemeId themeNow = eokas::RoseAxion::themeId();
            if (themeNow != mCaptionTheme)
            {
                mCaptionTheme = themeNow;
                syncNativeCaption(mNative);
            }
            this->uploadFont();
            mWindow.tick(delta);
            this->uploadFont();
            if (mSurface)
            {
                mRenderer.render(mSurface, mSpace);
            }
        }

    private:
        void uploadFont()
        {
            if (!mFont || !mWindow.primitive())
            {
                return;
            }
            if (mFont->takeAtlasDirty())
            {
                mWindow.primitive()->setPendingUpload(mFont->atlasRgba(), mFont->atlasSize());
            }
        }

        void bindInput()
        {
            mNative.onCloseQuery = [this]()
            {
                return mApp.requestClose();
            };
            mNative.onClose = [this]()
            {
                mRunning = false;
            };
            mNative.onClientSize = [this](float width, float height)
            {
                if (width < 1.0f || height < 1.0f)
                {
                    return;
                }
                mWidth = width;
                mHeight = height;
                if (mSurface)
                {
                    mRenderer.resize(mSurface, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
                }
                if (mCamera)
                {
                    mCamera->viewport.right = width;
                    mCamera->viewport.bottom = height;
                }
                mApp.resize(width, height);
            };
            mNative.onMouseMove = [this](float x, float y)
            {
                if (mApp.colorDropping())
                {
                    mApp.sampleColorDropper(x, y, false);
                }
                mWindow.onMouseMove(x, y);
            };
            mNative.onCursor = [this](float x, float y, eokas::NativeCursor& cursor)
            {
                if (!mApp.resizeCursorAt(x, y))
                {
                    return false;
                }
                cursor = eokas::NativeCursor::SizeWestEast;
                return true;
            };
            mNative.onMouseDown = [this](float x, float y, eokas::NativeMouseButton button)
            {
                if (mApp.colorDropping())
                {
                    if (button == eokas::NativeMouseButton::Right)
                    {
                        mApp.cancelColorDropper();
                        return;
                    }
                    if (button == eokas::NativeMouseButton::Left)
                    {
                        mApp.sampleColorDropper(x, y, true);
                        return;
                    }
                }
                mWindow.onMouseDown(x, y, static_cast<eokas::UIPointerCode>(static_cast<int>(button)));
            };
            mNative.onMouseUp = [this](float x, float y, eokas::NativeMouseButton button)
            {
                mWindow.onMouseUp(x, y, static_cast<eokas::UIPointerCode>(static_cast<int>(button)));
            };
            mNative.onMouseWheel = [this](float x, float y, float deltaX, float deltaY)
            {
                mWindow.onMouseWheel(x, y, deltaX, deltaY);
            };
            mNative.onKeyPress = [this](eokas::NativeKeyCode keyCode, bool, bool ctrl, bool shift, bool alt, bool repeat)
            {
                eokas::UIKeyEvent event;
                event.key = static_cast<eokas::UIKeyCode>(static_cast<int>(keyCode));
                event.ctrl = ctrl;
                event.shift = shift;
                event.alt = alt;
                event.repeat = repeat;
                mWindow.onKeyPress(event);
                return true;
            };
            mNative.onKeyChar = [this](uint32_t character)
            {
                mWindow.onKeyChar(character);
                return true;
            };
            mNative.onKeyRelease = [this](eokas::NativeKeyCode keyCode, bool, bool ctrl, bool shift, bool alt)
            {
                eokas::UIKeyEvent event;
                event.key = static_cast<eokas::UIKeyCode>(static_cast<int>(keyCode));
                event.ctrl = ctrl;
                event.shift = shift;
                event.alt = alt;
                mWindow.onKeyRelease(event);
                return true;
            };
        }

        eokas::NativeWindow mNative;
        eokas::Renderer mRenderer;
        eokas::Surface::Ref mSurface;
        eokas::Space mSpace;
        eokas::Camera::Ref mCamera;
        eokas::UIWindow mWindow;
        std::unique_ptr<eokas::UIFont> mFont;
        eokas::String mFontPath;
        eokas::RoseAxion::AxionApp mApp;
        float mWidth = 1280.0f;
        float mHeight = 800.0f;
        float mScale = 1.0f;
        bool mRunning = true;
        eokas::RoseAxion::RoseThemeId mCaptionTheme = eokas::RoseAxion::RoseThemeId::Light;
    };

}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    SetUnhandledExceptionFilter(roseAxionCrashFilter);
    try
    {
        Host host;
        if (!host.init())
        {
            MessageBoxW(nullptr, L"RoseAxion failed to start.", L"RoseAxion", MB_OK | MB_ICONERROR);
            return 1;
        }
        eokas::Timer timer;
        while (host.isOpen())
        {
            host.pump();
            if (!host.isOpen())
            {
                break;
            }
            float delta = static_cast<float>(eokas::TimeSpan(timer.elapse()).exactSeconds());
            host.tick(delta);
        }
        host.quit();
        return 0;
    }
    catch (const std::exception& error)
    {
        std::string text = error.what();
        MessageBoxA(nullptr, text.c_str(), "RoseAxion", MB_OK | MB_ICONERROR);
        return 1;
    }
    catch (...)
    {
        MessageBoxW(nullptr, L"RoseAxion encountered an unknown error.", L"RoseAxion", MB_OK | MB_ICONERROR);
        return 1;
    }
}
