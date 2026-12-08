#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// 教学页布局：[4 字节页头][槽位区 →][空闲空间][← 记录数据]
// 页头：0～1 字节存 lower，2～3 字节存 upper；空闲区为 [lower, upper)。
class Page {
public:
    // ===== 页布局常量与初始化 =====
    static constexpr std::size_t kPageSize = 8192;
    static constexpr std::uint16_t kHeaderSize = 4;

    // 每个槽位：记录起始位置 2 字节 + 记录长度 2 字节。
    static constexpr std::uint16_t kSlotSize = 4;

    // 空页只有页头：lower = 4，upper = 8192（页尾边界）。
    Page()
    {
        WriteU16(0, kHeaderSize);
        WriteU16(2, kPageSize);
    }

    // ===== 记录接口：按槽位编号插入和读取 =====
    bool InsertRecord(const std::uint8_t* data,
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

    bool ReadRecord(std::uint16_t slotId,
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

    // ===== 槽位接口：记录数量、位置和长度 =====
    std::uint16_t SlotCount() const
    {
        return static_cast<std::uint16_t>((Lower() - kHeaderSize) / kSlotSize);
    }

    bool ReadSlot(std::uint16_t slotid,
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

    // ===== 页状态：空闲空间的边界和大小 =====
    std::uint16_t Lower() const
    {
        return ReadU16(0);
    }

    std::uint16_t Upper() const
    {
        return ReadU16(2);
    }

    std::uint16_t FreeSpace() const
    {
        return Upper() - Lower();
    }

    // ===== 底层操作：分配空间、登记槽位和读取字节 =====
    // 插入数据并登记槽位；成功时 outOffset 返回数据位置，而不是槽位编号。
    // 调用者须保证 data 指向至少 size 字节的有效数据。
    bool InsertBytes(const std::uint8_t* data,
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

    // 读取一个字节；调用者须保证 offset < kPageSize。
    std::uint8_t ReadByte(std::size_t offset) const
    {
        return bytes_[offset];
    }
    const std::uint8_t* Data() const
    {
        return bytes_.data();
    }
    std::uint8_t* MutableData(){
        return bytes_.data();
    }

private:
    // ===== 内部编码：读写两个字节表示的整数 =====
    // 小端编码：低 8 位放前一个字节，高 8 位放后一个字节。
    void WriteU16(std::size_t offset, std::uint16_t value)
    {
        bytes_[offset] = static_cast<std::uint8_t>(value & 0xff);
        bytes_[offset + 1] = static_cast<std::uint8_t>(value >> 8);
    }

    // 按同样的小端规则，把两个字节还原成一个 16 位整数。
    std::uint16_t ReadU16(std::size_t offset) const
    {
        return static_cast<std::uint16_t>(
                bytes_[offset] |
                (static_cast<std::uint16_t>(bytes_[offset + 1]) << 8));
    }

    // ===== 页的存储空间 =====
    // 整张页的实际存储；{} 让所有字节初始为 0。
    std::array<std::uint8_t, kPageSize> bytes_{};
};
