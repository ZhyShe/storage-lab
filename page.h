#pragma once

#include <array>
#include<cstddef>
#include<cstdint>

class Page {
    public:
        static constexpr std::size_t kPageSize = 8192;
        static constexpr std::uint16_t kHeaderSize = 4;
        Page()
        {
            WriteU16(0,kHeaderSize);
            WriteU16(2,kPageSize);
        }
        bool InsertBytes(const std::uint8_t* data,
                std::size_t size,
                std::uint16_t& outOffset)
        {
            if (size > FreeSpace()) {
                return false;
            }
            const std::uint16_t newUpper = 
                static_cast<std::uint16_t>(Upper() - size);
            for (std::size_t i = 0; i < size; ++i) {
                bytes_[newUpper + i] = data[i];
            }
            WriteU16(2,newUpper);
            outOffset = newUpper;
            return true;
        }
        std::uint8_t ReadByte(std::size_t offset) const {
            return bytes_[offset];
        }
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
    private:
        void WriteU16(std::size_t offset, std::uint16_t value)
        {
            bytes_[offset] = static_cast<std::uint8_t>(value & 0xff);
            bytes_[offset+1] = static_cast<std::uint8_t>(value>>8);
        }

        std::uint16_t ReadU16(std::size_t offset) const
        {
            return static_cast<std::uint16_t>(
                    bytes_[offset] | 
                    (static_cast<std::uint16_t>(bytes_[offset+1]) << 8));
        }

        std::array<std::uint8_t,kPageSize> bytes_{};
};
