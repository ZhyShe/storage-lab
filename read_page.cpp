#include "page.h"

#include <fstream>
#include <iostream>

int main() {

    std::ifstream input("page.bin", std::ios::binary);
    if (!input.is_open()){

        std::cerr<<"Cannot open page.bin\n";
        return 1;
    }

    Page loadedPage;
    input.read(reinterpret_cast<char*>(loadedPage.MutableData()),Page::kPageSize);
    if (!input){
        std::cerr << "Failed to read a complete page\n";
        return 1;
    }
    std::cout << "slot count: " << loadedPage.SlotCount() << '\n';

    std::array<std::uint8_t, 10>buffer{};
    std::uint16_t lenghth = 0;
    bool ReadOk = loadedPage.ReadRecord(0, buffer.data(), buffer.size(), lenghth);

    if (!ReadOk){
        std::cerr<<"Failed to read record\n";
        return 1;
    }

    for (std::uint16_t i = 0; i< lenghth; i++){
        std::cout<<static_cast<char>(buffer[i]);
    }

    std::cout<<"\n";
}
