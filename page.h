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
    Page();

    // ===== 记录接口：按槽位编号插入和读取 =====
    bool InsertRecord(const std::uint8_t* data,
                      std::size_t size,
                      std::uint16_t& slotId);

    bool ReadRecord(std::uint16_t slotId,
                    std::uint8_t* destination,
                    std::size_t capacity,
                    std::uint16_t& outSize) const;

    // ===== 槽位接口：记录数量、位置和长度 =====
    std::uint16_t SlotCount() const;

    bool ReadSlot(std::uint16_t slotid,
                  std::uint16_t& outoffset,
                  std::uint16_t& outsize) const;

    // ===== 页状态：空闲空间的边界和大小 =====
    std::uint16_t Lower() const;

    std::uint16_t Upper() const;

    std::uint16_t FreeSpace() const;

    // ===== 底层操作：分配空间、登记槽位和读取字节 =====
    // 插入数据并登记槽位；成功时 outOffset 返回数据位置，而不是槽位编号。
    // 调用者须保证 data 指向至少 size 字节的有效数据。
    bool InsertBytes(const std::uint8_t* data,
                     std::size_t size,
                     std::uint16_t& outOffset);

    // 读取一个字节；调用者须保证 offset < kPageSize。
    std::uint8_t ReadByte(std::size_t offset) const;
    const std::uint8_t* Data() const;
    std::uint8_t* MutableData();

private:
    // ===== 内部编码：读写两个字节表示的整数 =====
    // 小端编码：低 8 位放前一个字节，高 8 位放后一个字节。
    void WriteU16(std::size_t offset, std::uint16_t value);

    // 按同样的小端规则，把两个字节还原成一个 16 位整数。
    std::uint16_t ReadU16(std::size_t offset) const;

    // ===== 页的存储空间 =====
    // 整张页的实际存储；{} 让所有字节初始为 0。
    std::array<std::uint8_t, kPageSize> bytes_{};
};
