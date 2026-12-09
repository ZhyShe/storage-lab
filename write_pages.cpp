#include "page.h"
#include <fstream>
#include <iostream>


int main(){
    Page page0;
    Page page1;

    const std::uint8_t data[] = {'h', 'e', 'l', 'l', 'o'};
    std::uint16_t slotId = 0;
    bool inserted = page0.InsertRecord(data, sizeof(data), slotId);

    if (!inserted) {
        std::cerr << "Failed to insert hello\n";
        return 1;
    }

    std::cout << "hello slot: " << slotId << '\n';


    const std::uint8_t data1[] = {'w', 'o', 'r', 'l', 'd'};
    std::uint16_t slotId1 = 0;
    bool inserted1 = page1.InsertRecord(data1, sizeof(data1), slotId1);

    if (!inserted1) {
        std::cerr << "Failed to insert world\n";
        return 1;
    }

    std::cout << "world slot: " << slotId1 << '\n';

    std::ofstream file("pages.bin", std::ios::binary | std::ios::trunc);
    if (!file){
        std::cerr<<"Cannot open pages.bin\n";
        return 1;
    }

    file.write(reinterpret_cast<const char*>(page0.Data()), Page::kPageSize);
    file.write(reinterpret_cast<const char*>(page1.Data()), Page::kPageSize);

    file.close();
    if (!file) {
        std::cerr << "Failed to write or close pages.bin\n";
        return 1;
    }

    std::ifstream input("pages.bin",std::ios::binary);

    input.seekg(Page::kPageSize, std::ios::beg);

    if(!input){
        std::cerr<<"Failed to seek to page 1\n";
        return 1;
    }

    Page loadedPage;

    input.read(reinterpret_cast<char*>(loadedPage.MutableData()),Page::kPageSize);
    if (!input){
        std::cerr<<"Failed to read a complete page\n";
        return 1;
    }
    std::cout<<"slot count: "<< loadedPage.SlotCount() <<'\n';

    std::array<std::uint8_t,10>buffer{};
    std::uint16_t length = 0;
    bool readOk = loadedPage.ReadRecord(
        0, buffer.data(), buffer.size(), length);

    if (!readOk) {
        std::cerr << "Failed to read record\n";
        return 1;
    }

    for (std::size_t i = 0; i < length; i++) {
        std::cout << static_cast<char>(buffer[i]);
    }
    std::cout << '\n';


}
