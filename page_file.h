#pragma once

#include "page.h"
#include <fstream>

class PageFile {
    public:
        bool Open(const char* path);
        bool ReadPage(std::uint32_t pageId, Page& page);
        bool WritePage(std::uint32_t pageId, const Page& page);
        bool Flush();
    private:
        std::fstream file_;

};
