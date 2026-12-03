#include "page.h"

#include <cassert>
#include <iostream>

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

}
