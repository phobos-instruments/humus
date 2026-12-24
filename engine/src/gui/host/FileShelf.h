// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>

namespace hum {

namespace browser { class FileIndex; }

class FileShelf {
public:
    struct FolderAnswer {
        std::string added;
        bool declined = false;
        bool busy = false;
    };
    virtual ~FileShelf() = default;
    virtual void readIndex(const std::function<void(const browser::FileIndex&)>& read) = 0;
    virtual bool indexing() = 0;
    virtual void askForFolder(const std::string& path, const std::string& why,
                              std::function<void(FolderAnswer)> done) = 0;
};

}
