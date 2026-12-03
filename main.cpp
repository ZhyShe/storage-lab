#include "page.h"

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

    std::cout << "page size: " << sizeof(page) << '\n';
    std::cout << "lower: " << page.Lower() << '\n';
    std::cout << "upper: " << page.Upper() << '\n';
    std::cout << "free space: " << page.FreeSpace() << '\n';

    const std::uint8_t data[] = {'h', 'e', 'l', 'l', 'o'};
    std::uint16_t offset = 0;

    bool success = page.InsertBytes(data, sizeof(data), offset);

    assert(success);
    assert(offset == 8187);
    assert(page.Lower() == 4);
    assert(page.Upper() == 8187);
    assert(page.FreeSpace() == 8183);

    for (std::size_t i = 0; i < sizeof(data); i++){
        assert(page.ReadByte(offset + i) == data[i]);
    }

    const std::uint8_t data2[] = {'a', 'b','c'};
    std::uint16_t offset2 = 0;

    bool success2 = page.InsertBytes(data2, sizeof(data2), offset2);
    assert(success2);
    assert(offset2 == 8184);
    assert(page.Lower() == 4);
    assert(page.Upper() == 8184);
    assert(page.FreeSpace() == 8180);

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
    assert(page.Lower() == 4);
    assert(page.Upper() == 8184);
    assert(page.FreeSpace() == 8180);
    for (std::size_t i = 0; i < sizeof(data2); i++) {
        assert(page.ReadByte(offset2 + i) == data2[i]);
    }

    for (std::size_t i = 0; i < sizeof(data); i++) {
        assert(page.ReadByte(offset + i) == data[i]);
    }

    const std::array<std::uint8_t, 8180>almost{};
    std::uint16_t offset4 = 0;

    bool success3 = page.InsertBytes(almost.data(), almost.size(), offset4);

    assert(success3);
    assert(offset4 == 4);
    assert(page.Lower() == 4);
    assert(page.Upper() == 4);
    assert(page.FreeSpace() == 0);

    for (std::size_t i = 0; i < almost.size(); i++) {
        assert(page.ReadByte(offset4+i) == almost[i]);
    }

    for (std::size_t i = 0; i < sizeof(data2); i++){
        assert(page.ReadByte(offset2+i) == data2[i]);
    }

    for (std::size_t i = 0; i < sizeof(data); i++){
        assert(page.ReadByte(offset+i) == data[i]);
    }
}
