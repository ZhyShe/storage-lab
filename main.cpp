#include "page.h"
#include <fstream>
#include <cassert>
#include <iostream>
#include <array>
int main()
{
    Page page;

    static_assert(sizeof(Page) == Page::kPageSize,
                  "Page object must occupy exactly one page");

    assert(page.Lower() == 4);
    assert(page.Upper() == 8192);
    assert(page.FreeSpace() == 8188);
    assert(page.SlotCount() == 0);

    std::cout << "page size: " << sizeof(page) << '\n';
    std::cout << "lower: " << page.Lower() << '\n';
    std::cout << "upper: " << page.Upper() << '\n';
    std::cout << "free space: " << page.FreeSpace() << '\n';

    const std::uint8_t data[] = {'h', 'e', 'l', 'l', 'o'};
    std::uint16_t offset = 0;

    bool success = page.InsertBytes(data, sizeof(data), offset);

    assert(success);
    assert(offset == 8187);
    assert(page.Lower() == 8);
    assert(page.Upper() == 8187);
    assert(page.FreeSpace() == 8179);
    assert(page.SlotCount() == 1);
    std::uint16_t outoffset = 0;
    std::uint16_t outsize = 0;

    bool slotFound = page.ReadSlot(0, outoffset, outsize);
    assert(slotFound);
    assert(outsize == sizeof(data));

    for (std::uint16_t i = 0; i < outsize; i++) {
        assert(page.ReadByte(outoffset+i) == data[i]);
    }
    /*std::uint16_t slotcount = page.SlotCount();
    for (std::uint16_t = 0; i < slotcount; i++) {
        page.ReadSlot(slotid, outoffset, outsize);
        for (std::uin
    }*/

    for (std::size_t i = 0; i < sizeof(data); i++){
        assert(page.ReadByte(offset + i) == data[i]);
    }

    const std::uint8_t data2[] = {'a', 'b','c'};
    std::uint16_t offset2 = 0;

    bool success2 = page.InsertBytes(data2, sizeof(data2), offset2);
    assert(success2);
    assert(offset2 == 8184);
    assert(page.Lower() == 12);
    assert(page.Upper() == 8184);
    assert(page.FreeSpace() == 8172);
    assert(page.SlotCount() == 2);

    for (std::size_t i = 0; i < sizeof(data2); i++){
        assert(page.ReadByte(offset2+i) == data2[i]);
    }

    for (std::size_t i = 0; i < sizeof(data); i++){
        assert(page.ReadByte(offset+i) == data[i]);
    }
    const std::array<std::uint8_t, 8181> toolarge{};
    std::uint16_t offset3 = 123;
    bool inserted = page.InsertBytes(toolarge.data(), toolarge.size(), offset3);

    assert(!inserted);
    assert(offset3 == 123);
    assert(page.Lower() == 12);
    assert(page.Upper() == 8184);
    assert(page.FreeSpace() == 8172);
    assert(page.SlotCount() == 2);
    for (std::size_t i = 0; i < sizeof(data2); i++) {
        assert(page.ReadByte(offset2 + i) == data2[i]);
    }

    for (std::size_t i = 0; i < sizeof(data); i++) {
        assert(page.ReadByte(offset + i) == data[i]);
    }

    const std::array<std::uint8_t, 8168>almost{};
    std::uint16_t offset4 = 0;

    bool success3 = page.InsertBytes(almost.data(), almost.size(), offset4);

    assert(success3);
    assert(offset4 == 16);
    assert(page.Lower() == 16);
    assert(page.Upper() == 16);
    assert(page.FreeSpace() == 0);
    assert(page.SlotCount() == 3);

    for (std::size_t i = 0; i < almost.size(); i++) {
        assert(page.ReadByte(offset4+i) == almost[i]);
    }

    for (std::size_t i = 0; i < sizeof(data2); i++){
        assert(page.ReadByte(offset2+i) == data2[i]);
    }

    for (std::size_t i = 0; i < sizeof(data); i++){
        assert(page.ReadByte(offset+i) == data[i]);
    }
    // 从槽位 0 读取第一条记录的位置和长度。
    std::uint16_t recordOffset = 0;
    std::uint16_t recordSize = 0;

    bool found = page.ReadSlot(0, recordOffset, recordSize);

    assert(found);
    assert(recordOffset == 8187);
    assert(recordSize == 5);

    // 槽位 1 对应 abc。
    found = page.ReadSlot(1, recordOffset, recordSize);
    assert(found);
    assert(recordOffset == 8184);
    assert(recordSize == 3);

    // 槽位 2 对应最后插入的 8168 字节。
    found = page.ReadSlot(2, recordOffset, recordSize);
    assert(found);
    assert(recordOffset == 16);
    assert(recordSize == 8168);

    // 槽位 3 不存在；失败时输出参数应保持不变。
    recordOffset = 123;
    recordSize = 456;
    found = page.ReadSlot(3, recordOffset, recordSize);
    assert(!found);
    assert(recordOffset == 123);
    assert(recordSize == 456);

    std::array<std::uint8_t,10> data_check{};
    std::uint16_t length = 0;

    bool Readok = page.ReadRecord(0, data_check.data(), data_check.size(), length);

    assert(Readok);
    assert(length == sizeof(data));

    for (std::uint16_t i = 0; i < length; i++ ){
        assert(data_check[i] == data[i]);
    }

    std::ofstream file("page.bin",
            std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        std::cerr << "Cannot open page.bin\n";
        return 1;
    }
    file.write(reinterpret_cast<const char*>(page.Data()),Page::kPageSize);

    file.close();
    if (!file){
        std::cerr << "Failed to write or close page.bin\n";
        return 1;
    }

    std::ifstream input("page.bin", std::ios::binary);
    if (!input.is_open()) {
        std::cerr<<"Cannot open page.bin for reading\n";
        return 1;
    }
    Page loadedPage;

    input.read(reinterpret_cast<char*>(loadedPage.MutableData()), Page::kPageSize);

    if (!input){
        std::cerr<<"Failed to read a complete page\n";
        return 1;
    }

    // 检查从文件恢复的新页，而不是原来的内存页。
    assert(loadedPage.Lower() == 16);
    assert(loadedPage.Upper() == 16);
    assert(loadedPage.SlotCount() == 3);

    std::array<std::uint8_t, 10> restored{};
    std::uint16_t restoredSize = 0;
    bool restoredOk = loadedPage.ReadRecord(
        0, restored.data(), restored.size(), restoredSize);

    assert(restoredOk);
    assert(restoredSize == sizeof(data));
    for (std::size_t i = 0; i < restoredSize; i++) {
        assert(restored[i] == data[i]);
    }

    std::cout << "Page file round-trip verified: slot 0 contains hello\n";
}
