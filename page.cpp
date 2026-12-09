#include "page.h"

Page::Page()
{
    WriteU16(0, kHeaderSize);
    WriteU16(2, kPageSize);
}

bool Page::InsertRecord(const std::uint8_t* data,
                  std::size_t size,
                  std::uint16_t& slotId)
{
    const std::uint16_t newSlotId = SlotCount();
    std::uint16_t outOffset = 0;
    bool Insert = InsertBytes(data, size, outOffset);

    if (!Insert) {
        return false;
    }

    slotId = newSlotId;
    return true;
}

bool Page::ReadRecord(std::uint16_t slotId,
                std::uint8_t* destination,
                std::size_t capacity,
                std::uint16_t& outSize) const
{
    std::uint16_t outoffset = 0;
    std::uint16_t recordSize = 0;

    bool Found = ReadSlot(slotId, outoffset, recordSize);
    if (!Found) {
        return false;
    }

    if (recordSize > capacity) {
        return false;
    }

    for (std::uint16_t i = 0; i < recordSize; i++) {
        destination[i] = bytes_[outoffset + i];
    }

    outSize = recordSize;
    return true;
}

std::uint16_t Page::SlotCount() const
{
    return static_cast<std::uint16_t>((Lower() - kHeaderSize) / kSlotSize);
}

bool Page::ReadSlot(std::uint16_t slotid,
              std::uint16_t& outoffset,
              std::uint16_t& outsize) const
{
    if (slotid >= SlotCount()) {
        return false;
    }

    std::size_t slotoffset = static_cast<std::size_t>(kHeaderSize + slotid * kSlotSize);
    outoffset = ReadU16(slotoffset);
    outsize = ReadU16(slotoffset + 2);
    return true;
}

std::uint16_t Page::Lower() const
{
    return ReadU16(0);
}

std::uint16_t Page::Upper() const
{
    return ReadU16(2);
}

std::uint16_t Page::FreeSpace() const
{
    return Upper() - Lower();
}

bool Page::InsertBytes(const std::uint8_t* data,
                 std::size_t size,
                 std::uint16_t& outOffset)
{
    // 先检查槽位，再检查数据；失败时不修改页或 outOffset。
    if (FreeSpace() < kSlotSize) {
        return false;
    }

    if (size > static_cast<std::size_t>(FreeSpace() - kSlotSize)) {
        return false;
    }

    // 数据从页尾向前分配；源数组从 0 开始，目标从 newUpper 开始。
    const std::uint16_t newUpper =
        static_cast<std::uint16_t>(Upper() - size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes_[newUpper + i] = data[i];
    }

    // 当前 lower 就是新槽位的位置，每张页独立维护自己的边界。
    const std::uint16_t slotOffset = Lower();

    WriteU16(slotOffset, newUpper);
    WriteU16(slotOffset + 2, static_cast<std::uint16_t>(size));

    // 数据和槽位写好后，更新空闲区的两个边界。
    WriteU16(2, newUpper);
    WriteU16(0, slotOffset + kSlotSize);
    outOffset = newUpper;
    return true;
}

std::uint8_t Page::ReadByte(std::size_t offset) const
{
    return bytes_[offset];
}

const std::uint8_t* Page::Data() const
{
    return bytes_.data();
}

std::uint8_t* Page::MutableData()
{
    return bytes_.data();
}

void Page::WriteU16(std::size_t offset, std::uint16_t value)
{
    bytes_[offset] = static_cast<std::uint8_t>(value & 0xff);
    bytes_[offset + 1] = static_cast<std::uint8_t>(value >> 8);
}

std::uint16_t Page::ReadU16(std::size_t offset) const
{
    return static_cast<std::uint16_t>(
            bytes_[offset] |
            (static_cast<std::uint16_t>(bytes_[offset + 1]) << 8));
}
