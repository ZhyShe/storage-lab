#include "page_file.h"

bool PageFile::Open(const char* path){
    file_.open(path,
            std::ios::in | std::ios::out | std::ios::binary);
    return static_cast<bool>(file_);
}


bool PageFile::Create(const char* path){
    file_.open(path,
            std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc);
    return static_cast<bool>(file_);
}

bool PageFile::ReadPage(std::uint32_t pageId, Page& page){

    const std::streamoff offset = pageId * Page::kPageSize;
    
    file_.clear();
    file_.seekg(offset, std::ios::beg);
    file_.read(reinterpret_cast<char*>(page.MutableData()), Page::kPageSize);
    return static_cast<bool>(file_);
}



bool PageFile::WritePage(std::uint32_t pageId, const Page& page){

    const std::streamoff offset = pageId * Page::kPageSize;
    
    file_.clear();
    file_.seekp(offset, std::ios::beg);
    file_.write(reinterpret_cast<const char*>(page.Data()), Page::kPageSize);
    return static_cast<bool>(file_);
}

bool PageFile::Flush(){
    file_.flush();
    return static_cast<bool>(file_);
}
