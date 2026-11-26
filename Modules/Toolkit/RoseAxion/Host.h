#ifndef _EOKAS_ROSE_AXION_HOST_H_
#define _EOKAS_ROSE_AXION_HOST_H_

#include "./Header.h"

#include <functional>

namespace eokas {
    class UIWidget;
}

namespace eokas::RoseAxion {

    struct RoseUiHost
    {
        std::function<void()> requestRebuild;
        std::function<bool()> isRebuildingUi;
        std::function<void(const String&)> writeClipboard;
        std::function<String()> readClipboard;
        String font;
        float scale = 1.0f;
    };

    struct RoseInstanceEditorHost : RoseUiHost
    {
        std::function<void(const String&)> openExternal;
        std::function<String(const String& suggested)> pickFilePath;
        std::function<String(const String& suggested)> pickFolderPath;
        std::function<bool()> ctrlDown;
        UIWidget* overlay = nullptr;
    };

    inline float hostScale(float scale)
    {
        return scale < 0.5f ? 1.0f : scale;
    }

}

#endif
