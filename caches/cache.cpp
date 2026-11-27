#include <bit>
#include <cstddef>
#include <cstdint>
#include <array>
#include <cstring>
#include <optional>

template <size_t N>
concept PowerOfTwo = std::has_single_bit(N);

template<size_t CacheLineSize, typename Protocol>
    requires PowerOfTwo<CacheLineSize>
class CacheLine {
  public:
    uint32_t tag;
    std::array<char, CacheLineSize> value;
    Protocol::State state;
};

template <size_t NumberOfSets, size_t Associativity, size_t CacheLineSize, typename Protocol>
    requires (PowerOfTwo<NumberOfSets> && (Associativity > 0))
class Cache {
  public:
    Cache();

    template <typename T>
        requires std::is_trivially_copyable_v<T>
    std::optional<T> read(uint32_t address);

    template <typename T>
    void write(T value, uint32_t address);

  private:
    std::optional<CacheLine<CacheLineSize, Protocol>> get_line(uint32_t address);
    std::array<CacheLine<CacheLineSize, Protocol>, NumberOfSets * Associativity> cache;
};

uint32_t calculate_set_index(uint32_t address, size_t number_of_sets, size_t cache_line_size) {
    return (address / cache_line_size) % number_of_sets;
}

uint32_t get_address_tag(uint32_t address, size_t number_of_sets, size_t cache_line_size) {
    return address >> (std::countr_zero(number_of_sets) + std::countr_zero(cache_line_size));
}

template <size_t NumberOfSets, size_t Associativity, size_t CacheLineSize, typename Protocol>
    requires (PowerOfTwo<NumberOfSets> && (Associativity > 0))
std::optional<CacheLine<CacheLineSize, Protocol>> Cache<NumberOfSets, Associativity, CacheLineSize, Protocol>::get_line(uint32_t address) {
    uint32_t set_index = calculate_set_index(address, NumberOfSets, CacheLineSize);
    uint32_t tag = get_address_tag(address, NumberOfSets, CacheLineSize);

    for (size_t offset = 0; offset < Associativity; offset++) {
        size_t line_index = set_index * Associativity + offset;

        auto& line = cache[line_index];

        if (line.tag == tag) {
            return line;
        }
    }

    return std::nullopt;
}

template <size_t NumberOfSets, size_t Associativity, size_t CacheLineSize, typename Protocol>
    requires (PowerOfTwo<NumberOfSets> && (Associativity > 0))
template <typename T>
    requires std::is_trivially_copyable_v<T>
std::optional<T> Cache<NumberOfSets, Associativity, CacheLineSize, Protocol>::read(uint32_t address) {
    const auto line = get_line(address);
    if (line == std::nullopt) {
        return line;
    }

    std::optional<T> result;
    size_t data_start = address % CacheLineSize;
    void* data_start_ptr = line.value().value.data() + data_start;

    if (data_start + sizeof(T) <= CacheLineSize) {
        memcpy(static_cast<void*>(&result), data_start_ptr, sizeof(T));
    } else {
        const auto newline = get_line(address + sizeof(T));
        if (newline == std::nullopt) {
            return newline;
        }

        memcpy(static_cast<void*>(&result), data_start_ptr, CacheLineSize - data_start);
        memcpy(static_cast<char*>(&result) + CacheLineSize - data_start, newline.value().value.data(), data_start + sizeof(T) - CacheLineSize);
    }

    return result;
}
