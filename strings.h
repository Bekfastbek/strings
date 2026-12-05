#ifndef STRINGS_H
#define STRINGS_H
#include <cstdint>
#include <cstring>
#include <immintrin.h>
#include <istream>
#include <optional>
#include <ostream>
#include <type_traits>


// TODO: Add a split function (split should have different conditions like specific characters, whitespace, split_once, split limits, trim, strip prefix/postfix, preserving delimiter split)
// TODO: Add substrings and find functions (need to finish find, rfind, find_all)
// TODO: Figuring out iterators and collections since I am disallowing byte access and giving byte offset position due to UTF-8
// TODO: Vectorize some parts of the codebase
// TODO: UTF-8, just need to worry about byte offsets and validation
// TODO: benchmark against std::string
// TODO: Fix bugs duh (I am aware of a million bugs related to memory just give me time >:( I am just trying to get basic library working)
// TODO: Test cases and valgrind checks
// TODO: Documentation and making sure to do that and not be lazy


namespace strings {
typedef enum: std::uint8_t {
    // Makes the string object 24 bytes in size, use this to force the string object to a set width because by default the string size is size_t
    // Also makes the SSO buffer to hold 22 bytes maximum
    size_64,
    // Makes the string object 16 bytes in size, use this if you know that the size of the string you are holding does not exceed 2 gb in heap
    // Also makes the SSO buffer to hold 14 bytes maximum
    size_32,
    // Makes the string object 24 bytes or 16 bytes depending on CPU architecture, used as default parameter for CTAD
    size_default
} Size;


class str;

/* Mutable string type, template size is std::size_t by default but the other options are:
- size_64: Makes the string object 24 bytes in size
- size_32: Makes the string object 16 bytes in size
*/
template<Size S = size_default>
class string {
    using T = std::conditional_t<S == size_64, std::uint64_t, std::conditional_t<S == size_32, std::uint32_t, std::conditional_t<S == size_default, std::size_t, std::size_t>>>;
    static constexpr T SIZE_SSO = sizeof(T) + sizeof(T) + sizeof(char*);
    static constexpr T SIZE_T_MAX = ~(T(1) << (sizeof(T) * 8 - 1));
    friend class string;
    friend class str;


    union {
        struct {
            unsigned char* string;
            T capacity; // its size * 2 + 1 unless user pre-sizes during init or does a manual resize
            T size; // size should never reach the last bit so a flag at the last bit should be safe
        } string_;


        struct {
            unsigned char string[SIZE_SSO - 1];
            std::uint8_t size; // If the last bit is 1, its SSO else its heap
        } string_small;
    };


    template<Size Temp>
    // I will probably thank myself since it reduces a lot of boilerplate
    static auto get_len_and_data(const string<Temp>& object, std::size_t& len, const char*& data) -> void {
        if (object.is_short()) {
            data = object.string_small.string;
            len = object.string_small.size & 0x7F;
        } else {
            data = object.string_.string;
            len = object.string_.size;
        }
    }

    template<Size Temp>
    static auto realloc(string<Temp>& s1, std::size_t capacity) -> void {
        if (s1.is_short()) {
            std::uint8_t len = s1.string_small.size & 0x7F;
            auto temp = new unsigned char[capacity + 1];
            std::memcpy(temp, s1.string_small.string, len + 1);
            s1.string_.string = temp;
            s1.string_.size = len;
            s1.string_.capacity = capacity;
        } else {
            auto temp = new unsigned char[capacity + 1];
            std::memcpy(temp, s1.string_.string, s1.string_.size + 1);
            delete[] s1.string_.string;
            s1.string_.string = temp;
            s1.string_.capacity = capacity;
        }
    }

public:
    string() : string_small{} {
        string_small.size = 0x80;
    }

    // If user passes an integer in parenthesis, it will force a heap allocation so prevent SSO
    // in case they know that buffer will become heap allocated later on
    explicit string(std::size_t bytes) {
        string_.string = new unsigned char[bytes]; // I don't think anyone is stupid enough to allocate 0
        string_.string[0] = '\0';
        string_.size = 0;
        string_.capacity = bytes;
    }

    // Assigns string literal to struct
    string(const char* s) {
        std::size_t len = std::strlen(s);
        if (len < sizeof(string_small.string)) {
            std::memcpy(string_small.string, s, len + 1);
            string_small.size = len | 0x80;
        } else {
            string_.string = new unsigned char[len * 2 + 1];
            std::memcpy(string_.string, s, len + 1);
            string_.size = len;
            string_.capacity = len * 2 + 1;
        }
    }

    // Copy constructor, learned about it today but it copies the struct to the constructor so if i am correct
    // it triggers when strings::string string2 = string1;
    template<Size Temp>
    string(const string<Temp>& other) {
        const char* src;
        std::size_t len;
        get_len_and_data(other, len, src);
        if (len < sizeof(string_small.string)) {
            std::memcpy(string_small.string, src, len + 1);
            string_small.size = len | 0x80;
        } else {
            string_.string = new unsigned char[len * 2 + 1];
            std::memcpy(string_.string, src, len + 1);
            string_.size = len;
            string_.capacity = len * 2 + 1;
        }
    }

    // This basically copies the last byte which lets assume is the 16th byte (so 15 index) and checks its MSB value
    // This part is self reference: 00000000 & 10000000 (0x80) = false 10000000 & 10000000 = true
    [[nodiscard]] auto is_short() const -> bool {
        std::uint8_t byte;
        std::memcpy(&byte, reinterpret_cast<const char*>(this) + (SIZE_SSO - 1), 1);
        return byte & 0x80;
    }

    // Copy assignment constructor, if this is already initialized then it will get overridden i.e.
    // string2 = string1 where string2 already holds a value
    template<Size Temp>
    auto operator=(string<Temp> const& second) -> string& {
        if (this == &second) {
            return *this;
        }
        const char* src;
        std::size_t len;
        get_len_and_data(second, len, src);
        if (!is_short() && len < string_.capacity) {
            std::memcpy(string_.string, src, len + 1);
            string_.size = len;
            return *this;
        }
        if (!is_short()) {
            delete[] string_.string;
        }
        if (len < sizeof(string_small.string)) {
            std::memcpy(string_small.string, src, len + 1);
            string_small.size = len | 0x80;
        } else {
            string_.string = new unsigned char[len * 2 + 1];
            std::memcpy(string_.string, src, len + 1);
            string_.size = len;
            string_.capacity = len * 2 + 1;
        }
        return *this;
    }

    ~string() {
        if (!is_short()) {
            delete[] string_.string;
        }
    }

    template<Size Temp>
    // This shouldddd work with both string struct
    friend auto operator+(const string<Temp>& first, const string<Temp>& second) -> string {
        string res;
        std::size_t len1, len2;
        const char * src1, * src2;
        get_len_and_data(first, len1, src1);
        get_len_and_data(second, len2, src2);
        T total_len = len1 + len2;

        if (total_len < SIZE_SSO - 1) {
            std::memcpy(res.string_small.string, src1, len1);
            std::memcpy(res.string_small.string + len1, src2, len2 + 1);
            res.string_small.size = total_len | 0x80;
        } else {
            res.string_.string = new unsigned char[total_len * 2 + 1];
            std::memcpy(res.string_.string, src1, len1);
            std::memcpy(res.string_.string + len1, src2, len2 + 1);
            res.string_.size = total_len;
            res.string_.capacity = total_len * 2 + 1;
        }
        return res;
    }

    auto operator+=(const string& second) -> string& {
        std::size_t len1, len2;
        const char* src1;
        const char* src2;
        get_len_and_data(*this, len1, src1);
        get_len_and_data(second, len2, src2);
        std::size_t total_len = len1 + len2;

        if (total_len < SIZE_SSO - 1) {
            std::memcpy(string_small.string, src1, len1);
            std::memcpy(string_small.string + len1, src2, len2 + 1);
            string_small.size = total_len | 0x80;
        } else {
            string_.string = new unsigned char[total_len * 2 + 1];
            std::memcpy(string_.string, src1, len1);
            std::memcpy(string_.string + len1, src2, len2 + 1);
            string_.size = total_len;
            string_.capacity = total_len * 2 + 1;
        }
        return *this;
    }

    template<Size Temp>
    // Case where arg1 is struct and arg2 is string literal
    friend auto operator+(const string<Temp>& first, const char* second) -> string {
        string res;
        std::size_t len1;
        const char* src1;
        get_len_and_data(first, len1, src1);
        const std::size_t len2 = strlen(second);
        std::size_t total_len = len1 + len2;
        if (total_len < SIZE_SSO - 1) {
            std::memcpy(res.string_small.string, src1, len1);
            std::memcpy(res.string_small.string + len1, second, len2 + 1);
            res.string_small.size = total_len | 0x80;
        } else {
            res.string_.string = new unsigned char[total_len * 2 + 1];
            std::memcpy(res.string_.string, src1, len1);
            std::memcpy(res.string_.string + len1, second, len2 + 1);
            res.string_.size = total_len;
            res.string_.capacity = total_len * 2 + 1;
        }
        return res;
    }

    auto operator+=(const char* second) -> string& {
        std::size_t len1;
        const char* src1;
        get_len_and_data(*this, len1, src1);
        const std::size_t len2 = strlen(second);
        std::size_t total_len = len1 + len2;
        if (total_len < SIZE_SSO - 1) {
            std::memcpy(string_small.string, src1, len1);
            std::memcpy(string_small.string + len1, second, len2 + 1);
            string_small.size = total_len | 0x80;
        } else {
            string_.string = new unsigned char[total_len * 2 + 1];
            std::memcpy(string_.string, src1, len1);
            std::memcpy(string_.string + len1, second, len2 + 1);
            string_.size = total_len;
            string_.capacity = total_len * 2 + 1;
        }
        return *this;
    }

    template<Size Temp>
    // Case where arg1 is string literal and arg2 is struct
    friend auto operator+(const char* second, const string<Temp>& first) -> string {
        string res;
        std::size_t len1;
        const char* src1;
        get_len_and_data(first, len1, src1);
        const std::size_t len2 = strlen(second);
        std::size_t total_len = len1 + len2;
        if (total_len < SIZE_SSO - 1) {
            std::memcpy(res.string_small.string, second, len2);
            std::memcpy(res.string_small.string + len2, src1, len1 + 1);
            res.string_small.size = total_len | 0x80;
        } else {
            res.string_.string = new unsigned char[total_len * 2 + 1];
            std::memcpy(res.string_.string, second, len2);
            std::memcpy(res.string_.string + len2, src1, len1 + 1);
            res.string_.size = total_len;
            res.string_.capacity = total_len * 2 + 1;
        }
        return res;
    }

    template<Size Temp>
    // Move constructor
    string(string<Temp>&& other) noexcept {
        if (other.is_short()) {
            std::memcpy(string_small.string, other.string_small.string, (other.string_small.size & 0x7F) + 1);
            string_small.size = other.string_small.size;
            other.string_small.string[0] = '\0';
            other.string_small.size = 0x80;
        } else {
            string_.string = other.string_.string;
            string_.size = other.string_.size;
            string_.capacity = other.string_.capacity;
            other.string_.string = nullptr;
            other.string_.size = 0;
            other.string_.capacity = 0;
        }
    }

    template<Size Temp>
    // Move assign constructor
    auto operator=(string<Temp>&& other) noexcept -> string& {
        if (this == &other) {
            return *this;
        }
        if (other.is_short()) {
            std::size_t len = other.string_small.size & 0x7F;
            const char* src = other.string_small.string;
            // If a user pre-allocates capacity, it will respect that instead of converting back to SSO
            if (!is_short() && string_.capacity > len) {
                std::memcpy(string_.string, src, len + 1);
                string_.size = len;
            } else {
                if (!is_short()) {
                    delete[] string_.string;
                }
                std::memcpy(string_small.string, src, len + 1);
                string_small.size = len | 0x80;
            }
            other.string_small.string[0] = '\0';
            other.string_small.size = 0x80;
        } else {
            if (is_short()) {
                // So this SHOULD clear SSO state and just move to heap state
                string_small.string[0] = '\0';
                string_small.size = 0;
                string_.string = other.string_.string;
                string_.size = other.string_.size;
                string_.capacity = other.string_.capacity;
                other.string_.string = nullptr;
                other.string_.size = 0;
                other.string_.capacity = 0;
            } else {
                delete[] string_.string;
                string_.string = other.string_.string;
                string_.size = other.string_.size;
                string_.capacity = other.string_.capacity;
                other.string_.string = nullptr;
                other.string_.size = 0;
                other.string_.capacity = 0;
            }
        }
        return *this;
    }

    [[nodiscard]] auto size() const -> std::size_t {
        if (is_short()) {
            return string_small.size & 0x7F;
        }
        return string_.size;
    }

    // Temporarily added it to just check if an object is SSO or not but I need to flesh it out later
    [[nodiscard]] auto capacity() const noexcept -> std::size_t {
        if (is_short()) {
            return 0;
        }
        return string_.capacity;
    }

    [[nodiscard]] auto data() const noexcept -> const unsigned char* {
        if (is_short()) {
            return string_small.string;
        }
        return string_.string;
    }

    [[nodiscard]] auto c_str() const noexcept -> const char* {
        if (is_short()) {
            return reinterpret_cast<const char*>(string_small.string);
        }
        return reinterpret_cast<const char*>(string_.string);
    }

    template<Size Temp>
    // under progress, could be very buggy and slow, vectorization could help a lot in this
    [[nodiscard]] auto find(const string<Temp>& sub) -> std::optional<std::size_t> {
        // AVX2/AVX512 gate wouldn't make sense here and it would cause repetition, so a generic SSE branch should be fine for SSO strings
        // in case of both being SSO and "this" being SSO and sub being heap due to me allowing forced arbitrary heap allocation
        // for strings so if the size of sub isn't greater than "this"'s size then I will have to so the same thing as both SSO but with heap overhead
        // Only need to use it if bytes are less than 16
        const auto find_scalar = [](const char* a, const char* b, const std::uint8_t bytes) -> bool {
            // From what I understood, we are loading 4 general purpose registers and loading the buffers into those registers
            // and we are doing XOR with a and b to find if they are equal (since in XOR 1 XOR 1 is 0) and then an
            // OR operation to combine the two GPR into a single register and we compare if its 0 or not
            if (bytes >= 8) {
                std::uint64_t a1, b1, a2, b2;
                std::memcpy(&a1, a, 8);
                std::memcpy(&b1, b, 8);
                std::memcpy(&a2, a + (bytes - 8), 8);
                std::memcpy(&b2, b + (bytes - 8), 8);
                return ((a1 ^ b1) | (a2 ^ b2)) == 0;
            }
            if (bytes >= 4) {
                std::uint32_t a1, b1, a2, b2;
                std::memcpy(&a1, a, 4);
                std::memcpy(&b1, b, 4);
                std::memcpy(&a2, a + (bytes - 4), 4);
                std::memcpy(&b2, b + (bytes - 4), 4);
                return ((a1 ^ b1) | (a2 ^ b2)) == 0;
            }
            if (bytes >= 2) {
                std::uint16_t a1, b1, a2, b2;
                std::memcpy(&a1, a, 2);
                std::memcpy(&b1, b, 2);
                std::memcpy(&a2, a + (bytes - 2), 2);
                std::memcpy(&b2, b + (bytes - 2), 2);
                return ((a1 ^ b1) | (a2 ^ b2)) == 0;
            }
            return *a == *b;
        };
        if (sub.size() == 0) {
            return std::nullopt;
        }
        if (this->is_short()) {
            if (sub.is_short()) {
                std::uint8_t this_size_small = this->string_small.size & 0x7F;
                if ((sub.string_small.size & 0x7F) > this_size_small) {
                    return std::nullopt;
                }
                const __m128i first = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string));
                const __m128i ele = _mm_set1_epi8(sub.string_small.string[0]);
                std::uint32_t mask = _mm_movemask_epi8(_mm_cmpeq_epi8(first, ele));
                if (this->size() > 16) {
                    // Since the first 16 bytes don't have the start, we can just check once at the other end and do scalar comparisons
                    if (!mask) {
                        const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + (this->size() - 16)));
                        const std::uint16_t mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, ele));
                        if (!mask1) {
                            return std::nullopt;
                        }
                        std::uint8_t start = (this->size() - 16) + std::countr_zero(mask1);
                        while (start + sub.size() <= this->size()) {
                            if (find_scalar(&this->string_small.string[start], sub.string_small.string, sub.size())) {
                                return start;
                            }
                            ++start;
                        }
                        return std::nullopt;
                    }
                    std::uint8_t start = std::countr_zero(mask);
                    const std::uint16_t check = sub.size() < 16 ? (1 << sub.size()) - 1 : 0xFFFF;
                    if (sub.size() < 16) {
                        const __m128i substr = _mm_loadu_si128(reinterpret_cast<const __m128i*>(sub.string_small.string));
                        while (this->size() - start >= 16) {
                            const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + start));
                            const std::uint16_t mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, substr));
                            if ((check & mask1) == check) {
                                return start;
                            }
                            ++start;
                        }
                        while (start + sub.size() <= this->size()) {
                            if (find_scalar(&this->string_small.string[start], sub.string_small.string, sub.size())) {
                                return start;
                            }
                            ++start;
                        }
                        return std::nullopt;
                    }
                    std::uint16_t mask1{};
                    const __m128i substr = _mm_loadu_si128(reinterpret_cast<const __m128i*>(sub.string_small.string));
                    while (start + sub.size() <= this->size()) {
                        const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + start));
                        mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, substr));
                        if ((check & mask1) == check && sub.size() == 16) {
                            return start;
                        }
                        if (Temp != size_32 && (check & mask1) == check) {
                            if (find_scalar(&this->string_small.string[start + 16], &sub.string_small.string[16], sub.size() - 16)) {
                                return start;
                            }
                        }
                        ++start;
                    }
                    return std::nullopt;
                }
                mask &= (1u << (this->size() - sub.size() + 1)) - 1;
                while (mask) {
                    const std::uint8_t i = std::countr_zero(mask);
                    if (find_scalar(&this->string_small.string[i], sub.string_small.string, sub.size())) {
                        return i;
                    }
                    mask &= mask - 1;
                }
                return std::nullopt;
            }
            if (sub.size() > this->size()) {
                return std::nullopt;
            }
            const __m128i first = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string));
            const __m128i ele = _mm_set1_epi8(sub.string_.string[0]);
            std::uint32_t mask = _mm_movemask_epi8(_mm_cmpeq_epi8(first, ele));
            if (this->size() > 16) {
                // Since the first 16 bytes don't have the start, we can just check once at the other end and do scalar comparisons
                if (!mask) {
                    const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + (this->size() - 16)));
                    const std::uint16_t mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, ele));
                    if (!mask1) {
                        return std::nullopt;
                    }
                    std::uint8_t start = (this->size() - 16) + std::countr_zero(mask1);
                    while (start + sub.size() <= this->size()) {
                        if (find_scalar(&this->string_small.string[start], sub.string_.string, sub.size())) {
                            return start;
                        }
                        ++start;
                    }
                    return std::nullopt;
                }
                std::uint8_t start = std::countr_zero(mask);
                const std::uint16_t check = sub.size() < 16 ? (1 << sub.size()) - 1 : 0xFFFF;
                if (sub.size() < 16) {
                    const __m128i substr = _mm_loadu_si128(reinterpret_cast<const __m128i*>(sub.string_.string));
                    while (this->size() - start >= 16) {
                        const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + start));
                        const std::uint16_t mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, substr));
                        if ((check & mask1) == check) {
                            return start;
                        }
                        ++start;
                    }
                    while (start + sub.size() <= this->size()) {
                        if (find_scalar(&this->string_small.string[start], sub.string_.string, sub.size())) {
                            return start;
                        }
                        ++start;
                    }
                    return std::nullopt;
                }
                std::uint16_t mask1{};
                const __m128i substr = _mm_loadu_si128(reinterpret_cast<const __m128i*>(sub.string_.string));
                while (start + sub.size() <= this->size()) {
                    const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(this->string_small.string + start));
                    mask1 = _mm_movemask_epi8(_mm_cmpeq_epi8(second, substr));
                    if ((check & mask1) == check && sub.size() == 16) {
                        return start;
                    }
                    if ((check & mask1) == check) {
                        if (find_scalar(&this->string_small.string[start + 16], &sub.string_.string[16], sub.size() - 16)) {
                            return start;
                        }
                    }
                    ++start;
                }
                return std::nullopt;
            }
            mask &= (1u << (this->size() - sub.size() + 1)) - 1;
            while (mask) {
                const std::uint8_t i = std::countr_zero(mask);
                if (find_scalar(&this->string_small.string[i], sub.string_.string, sub.size())) {
                    return i;
                }
                mask &= mask - 1;
            }
            return std::nullopt;
        }
        // This is for finding from stack substring and searching in heap allocated string, I will make 3 paths
        // for x86_64 i.e. AVX512, AVX2, SSE4.2 and maybe SWAR fallback
        if (sub.is_short()) {
            if (sub.size() > this->size()) {
                return std::nullopt;
            }
#ifdef __AVX512BW__
            std::size_t i = 0; std::size_t size_tail = this->size() % 64; std::size_t size_vectorized = this->size() - size_tail; while (i != size_vectorized) {
                __m512i first = _mm512_loadu_epi8(reinterpret_cast<const __m512i*>this->string_.string + i);
                __m512i ele = _mm512_set1_epi8(sub.string_small.string[0]);
                __mmask32 mask = _mm512_cmpeq_epi8_mask(first, ele);
                if (mask != 0) {
                    std::uint8_t j = 0;

                    if (sub.size() >= 16) {
                        std::uint8_t sub_size_tail = sub.size() % 16;
                        std::uint8_t sub_size_vectorized = sub.size() - sub_size_tail;
                    } else {
                    }
                    while ()
                }
            }
#elifdef __AVX2__

#endif
        }
        return std::nullopt;
    }

    template<Size Temp = size_default, typename ptr> requires std::is_convertible_v<ptr, const char*> && std::is_pointer_v<std::decay_t<ptr>>
    [[nodiscard]] static auto slice_owned(const char* src, const std::size_t size, const std::size_t start, const std::size_t end) noexcept -> std::optional<string<Temp>> {
        if (src == nullptr || start > end || end > size) {
            return std::nullopt;
        }
        const std::size_t bytes = end - start;
        if (bytes < 23 && Temp != size_32) {
            string<Temp> temp;
            std::memcpy(temp.string_small.string, src + start, bytes);
            temp.string_small.string[bytes] = '\0';
            temp.string_small.size = bytes | 0x80;
            return std::move(temp);
        }
        if (bytes < 15) {
            string<Temp> temp;
            std::memcpy(temp.string_small.string, src + start, bytes);
            temp.string_small.string[bytes] = '\0';
            temp.string_small.size = bytes | 0x80;
            return std::move(temp);
        }
        if (bytes > 2147483647 && Temp == size_32) {
            return std::nullopt;
        }
        string<Temp> temp(bytes * 2);
        std::memcpy(temp.string_.string, src + start, bytes);
        temp.string_.string[bytes] = '\0';
        temp.string_.size = bytes;
        return std::move(temp);
    }

    template<Size Temp = size_default>
    auto slice_owned(const std::size_t start) const noexcept -> std::optional<string<Temp>> {
        const std::size_t size = this->size();
        return slice_owning<Temp>(this->data(), size, start, size);
    }

    template<Size Temp = size_default>
    auto slice_owned(const std::size_t start, const std::size_t end) const noexcept -> std::optional<string<Temp>> {
        const std::size_t size = this->size();
        return slice_owning<Temp>(this->data(), size, start, end);
    }

    template<Size Temp = size_default>
    [[nodiscard]] static auto slice_owned(const string& src, const std::size_t start) noexcept -> std::optional<string<Temp>> {
        const std::size_t size = src.size();
        return slice_owning<Temp>(src.data(), size, start, size);
    }

    template<Size Temp = size_default>
    [[nodiscard]] static auto slice_owned(const string& src, const std::size_t start, const std::size_t end) noexcept -> std::optional<string<Temp>> {
        const std::size_t size = src.size();
        return slice_owning<Temp>(src.data(), size, start, end);
    }

    template<Size Temp = size_default>
    [[nodiscard]] static auto slice_owned(const char* src, const std::size_t start) noexcept -> std::optional<string<Temp>> {
        if (src == nullptr) {
            return std::nullopt;
        }
        const std::size_t size = std::strlen(src);
        return slice_owned<Temp>(src, size, start, size);
    }

    auto reserve(std::size_t bytes) -> void {
        std::size_t len, current_capacity;
        const char* src;
        get_len_and_data(*this, len, src);
        if (bytes < len) {
            std::abort();
        }
        if (bytes > SIZE_T_MAX) {
            std::abort();
        }
        if (is_short()) {
            current_capacity = sizeof(string_small.string);
        } else {
            current_capacity = string_.capacity;
        }
        if (bytes == current_capacity) {
            return;
        }
        if (bytes < sizeof(string_small.string)) {
            char temp[sizeof(string_small.string)];
            std::memcpy(temp, src, len + 1);
            if (!is_short()) {
                delete[] string_.string;
            }
            std::memcpy(string_small.string, temp, len + 1);
            string_small.size = len | 0x80;
        } else {
            auto buf = new unsigned char[bytes];
            std::memcpy(buf, src, len + 1);
            if (!is_short()) {
                delete[] string_.string;
            }
            string_.string = buf;
            string_.size = len;
            string_.capacity = bytes;
        }
    }

    friend auto operator<<(std::ostream& out, const string& s) -> std::ostream& {
        if (s.is_short()) {
            out.write(s.string_small.string, (s.string_small.size & 0x7F));
        } else {
            out.write(s.string_.string, s.string_.size);
        }
        return out;
    }

    friend auto operator>>(std::istream& in, string& s) -> std::istream& {
        if (s.is_short()) {
            s.string_small.string[0] = '\0';
            s.string_small.size = 0x80;
        } else {
            // This should be fine since we never read past size so even if there is anything past the null terminator, it won't be read
            s.string_.string[0] = '\0';
            s.string_.size = 0;
        }
        char temp;
        while (in.get(temp) && std::isspace(temp)) {
        }
        if (!in) {
            return in;
        }
        do {
            if (std::isspace(temp)) {
                in.unget();
                break;
            }
            if (s.is_short()) {
                if (std::uint8_t sso_len = s.string_small.size & 0x7F; (sso_len) == (SIZE_SSO - 2)) {
                    realloc(s, sso_len * 2);
                    s.string_.string[s.string_.size++] = temp;
                } else {
                    s.string_small.string[sso_len++] = temp;
                    ++s.string_small.size;
                }
            } else {
                if ((s.string_.size * 4) >= (s.string_.capacity * 3)) {
                    realloc(s, s.string_.capacity * 2);
                }
                s.string_.string[s.string_.size++] = temp;
            }
        } while (in.get(temp));
        if (s.is_short()) {
            s.string_small.string[s.string_small.size & 0x7F] = '\0';
        } else {
            s.string_.string[s.string_.size] = '\0';
        }
        return in;
    }

    [[nodiscard]] auto operator<=>(const char* other) const noexcept -> std::strong_ordering {
        std::size_t min_len, len1;
        const std::size_t len2 = std::strlen(other);
        const char* str1;
        get_len_and_data(*this, len1, str1);
        if (len1 < len2) {
            min_len = len1;
        } else {
            min_len = len2;
        }
        if (const int cmp = std::memcmp(str1, other, min_len); cmp != 0) {
            if (cmp < 0) {
                return std::strong_ordering::less;
            }
            return std::strong_ordering::greater;
        }
        return len1 <=> len2;
    }

    [[nodiscard]] auto operator==(const char* other) const noexcept -> bool {
        std::size_t len1;
        const char* str1;
        get_len_and_data(*this, len1, str1);
        const std::size_t len2 = std::strlen(other);
        return len1 == len2 && std::memcmp(str1, other, len1) == 0;
    }

    template<Size Temp>
    [[nodiscard]] auto operator<=>(const string<Temp>& other) const noexcept -> std::strong_ordering {
        std::size_t min_len, len1;
        const char* str1;
        get_len_and_data(*this, len1, str1);
        const std::size_t len2 = other.size();
        const char* str2 = other.data();
        if (len1 < len2) {
            min_len = len1;
        } else {
            min_len = len2;
        }
        if (const int cmp = std::memcmp(str1, str2, min_len); cmp != 0) {
            if (cmp < 0) {
                return std::strong_ordering::less;
            }
            return std::strong_ordering::greater;
        }
        return len1 <=> len2;
    }

    template<Size Temp>
    [[nodiscard]] auto operator==(const string<Temp>& other) const noexcept -> bool {
        std::size_t len1;
        const char* str1;
        get_len_and_data(*this, len1, str1);
        const std::size_t len2 = other.size();
        const char* str2 = other.data();
        return len1 == len2 && std::memcmp(str1, str2, len1) == 0;
    }

    auto operator<=>(const str& other) const noexcept -> std::strong_ordering;

    auto operator==(const str& other) const noexcept -> bool;

    [[nodiscard]] constexpr auto begin() const noexcept -> const unsigned char* {
        return this->data();
    }

    [[nodiscard]] constexpr auto end() const noexcept -> const unsigned char* {
        if (is_short()) {
            return string_small.string + (string_small.size & 0x7F);
        }
        return string_.string + string_.size;
    }

    auto force_dealloc() -> void {
        if (is_short()) {
            string_small.string[0] = '\0';
            string_small.size = 0x80;
        } else {
            delete[] string_.string;
            string_.string = nullptr;
            string_.capacity = 0;
            string_small.size = 0x80;
        }
    }
};


string(const char*) -> string<>;


// Immutable string type (functionally same as &str from Rust and std::string_view from libc++)
class str {
    const unsigned char* str_;
    std::size_t size_;
    friend class string<>;

public:
    str() {
        str_ = nullptr;
        size_ = 0;
    }

    str(const char* s) {
        str_ = reinterpret_cast<const unsigned char*>(s);
        size_ = std::strlen(s);
    }

    str(const char* s, const std::size_t size) {
        str_ = reinterpret_cast<const unsigned char*>(s);
        size_ = size;
    }

    str(const unsigned char* s) {
        str_ = s;
        size_ = std::strlen(reinterpret_cast<const char*>(s));
    }

    str(const unsigned char* s, const std::size_t size) {
        str_ = s;
        size_ = size;
    }

    str(const string<>& s) noexcept {
        // Can't use get_len_and_data() because of template datatype mismatch :(
        if (s.is_short()) {
            str_ = reinterpret_cast<const unsigned char*>(s.string_small.string);
            size_ = s.string_small.size & 0x7F;
        } else {
            str_ = s.string_.string;
            size_ = s.string_.size;
        }
    }

    [[nodiscard]] constexpr auto data() const noexcept -> const unsigned char* {
        return str_;
    }

    [[nodiscard]] constexpr auto c_str() const noexcept -> const char* {
        return reinterpret_cast<const char*>(str_);
    }

    [[nodiscard]] constexpr auto size() const noexcept -> std::size_t {
        return size_;
    }

    friend auto operator<<(std::ostream& out, const str& s) -> std::ostream& {
        out.write(s.c_str(), static_cast<long>(s.size()));
        return out;
    }

    [[nodiscard]] auto operator<=>(const str& other) const noexcept -> std::strong_ordering {
        std::size_t min_len;
        if (size() < other.size()) {
            min_len = size();
        } else {
            min_len = other.size();
        }
        if (const int cmp = std::memcmp(this->data(), other.data(), min_len); cmp != 0) {
            if (size() < other.size()) {
                return std::strong_ordering::less;
            }
            return std::strong_ordering::greater;
        }
        return size() <=> other.size();
    }

    [[nodiscard]] auto operator==(const str& other) const noexcept -> bool {
        return size() == other.size() && std::memcmp(this->data(), other.data(), size()) == 0;
    }

    template<Size Temp>
    [[nodiscard]] auto operator<=>(const string<Temp>& other) const noexcept -> std::strong_ordering {
        std::size_t min_len;
        if (other.is_short()) {
            if (size() < other.string_small.size) {
                min_len = size();
            } else {
                min_len = other.string_small.size;
            }
            if (const int cmp = std::memcmp(this->data(), other.string_small.string, min_len); cmp != 0) {
                if (size() < other.string_small.size) {
                    return std::strong_ordering::less;
                }
                return std::strong_ordering::greater;
            }
            return size() <=> other.string_small.size;
        }
        if (size_ < other.string_.size) {
            min_len = size();
        } else {
            min_len = other.string_.size;
        }
        if (const int cmp = std::memcmp(this->data(), other.string_.string, min_len); cmp != 0) {
            if (size() < other.string_.size) {
                return std::strong_ordering::less;
            }
            return std::strong_ordering::greater;
        }
        return size() <=> other.string_.size;
    }

    template<Size Temp>
    [[nodiscard]] auto operator==(const string<Temp>& other) const noexcept -> bool {
        return size() == other.size() && std::memcmp(this->data(), other.data(), size()) == 0;
    }

    [[nodiscard]] auto operator<=>(const char* other) const noexcept -> std::strong_ordering {
        std::size_t min_len;
        const std::size_t c_size = std::strlen(other);
        if (size() < c_size) {
            min_len = size();
        } else {
            min_len = c_size;
        }
        if (const std::size_t cmp = std::memcmp(this->data(), other, min_len); cmp != 0) {
            if (cmp < 0) {
                return std::strong_ordering::less;
            }
            return std::strong_ordering::greater;
        }
        return size() <=> c_size;
    }

    [[nodiscard]] auto operator==(const char* other) const noexcept -> bool {
        return size() == std::strlen(other) && std::memcmp(this->data(), other, size()) == 0;
    }

    [[nodiscard]] constexpr auto begin() const noexcept -> const unsigned char* {
        return str_;
    }

    [[nodiscard]] constexpr auto end() const noexcept -> const unsigned char* {
        return str_ + size();
    }

    [[nodiscard]] static auto slice(const char* src, const std::size_t size, const std::size_t start, const std::size_t end) noexcept -> std::optional<str> {
        if (src == nullptr || start > end || end > size) {
            return std::nullopt;
        }
        return str(src + start, end - start);
    }

    [[nodiscard]] static auto slice_cstr(const char* src, const std::size_t size, const std::size_t start, const std::size_t end) noexcept -> std::optional<str> {
        if (src == nullptr || start > end || end > size) {
            return std::nullopt;
        }
        return str(src + start, end - start);
    }

    [[nodiscard]] auto slice(const std::size_t start) const noexcept -> std::optional<str> {
        return slice(this->c_str(), this->size(), start, this->size());
    }

    [[nodiscard]] auto slice(const std::size_t start, const std::size_t end) const noexcept -> std::optional<str> {
        return slice(this->c_str(), this->size(), start, end);
    }

    template<Size Temp = size_default>
    static auto slice(const string<Temp>&&, std::size_t) = delete;

    template<Size Temp = size_default>
    static auto slice(const string<Temp>&&, std::size_t, std::size_t) = delete;

    template<Size Temp = size_default>
    [[nodiscard]] static auto slice(const string<Temp>& src, const std::size_t start) noexcept -> std::optional<str> {
        const std::size_t size = src.size();
        return slice(src.data(), size, start, size);
    }

    template<Size Temp = size_default>
    [[nodiscard]] static auto slice(const string<Temp>& src, const std::size_t start, const std::size_t end) noexcept -> std::optional<str> {
        const std::size_t size = src.size();
        return slice(src.data(), size, start, end);
    }

    [[nodiscard]] static auto slice(const str& src, const std::size_t start) noexcept -> std::optional<str> {
        const std::size_t size = src.size();
        return slice(src.c_str(), size, start, size);
    }

    [[nodiscard]] static auto slice(const str& src, const std::size_t start, const std::size_t end) noexcept -> std::optional<str> {
        const std::size_t size = src.size();
        return slice(src.c_str(), size, start, end);
    }

    [[nodiscard]] static auto slice_cstr(const char* src, const std::size_t start) noexcept -> std::optional<str> {
        if (src == nullptr) {
            return std::nullopt;
        }
        const std::size_t size = std::strlen(src);
        return slice(src, size, start, size);
    }
};


template<Size Temp>
[[nodiscard]] auto string<Temp>::operator<=>(const str& other) const noexcept -> std::strong_ordering {
    std::size_t min_len;
    std::size_t len1;
    const char* str1;
    get_len_and_data(*this, len1, str1);
    if (len1 < other.size()) {
        min_len = len1;
    } else {
        min_len = other.size();
    }
    if (const int cmp = std::memcmp(str1, other.data(), min_len); cmp != 0) {
        if (cmp < 0) {
            return std::strong_ordering::less;
        }
        return std::strong_ordering::greater;
    }
    return len1 <=> other.size();
}

template<Size Temp>
[[nodiscard]] auto string<Temp>::operator==(const str& other) const noexcept -> bool {
    return this->size() == other.size() && std::memcmp(this->data(), other.data(), other.size()) == 0;
}

template<Size Temp = size_default>
[[nodiscard]] static auto slice_owned(const str& src, const std::size_t start) noexcept -> std::optional<string<Temp>> {
    const std::size_t size = src.size();
    return slice_owned<Temp>(src.data(), size, start, size);
}

template<Size Temp = size_default>
[[nodiscard]] static auto slice_owned(const str& src, const std::size_t start, const std::size_t end) noexcept -> std::optional<string<Temp>> {
    const std::size_t size = src.size();
    return slice_owned<Temp>(src.data(), size, start, end);
}
}


template<strings::Size Temp>
struct std::formatter<strings::string<Temp>> : std::formatter<std::string_view> {
    auto format(const strings::string<Temp>& string, std::format_context& ctx) const {
        return std::formatter<std::string_view>::format(string.c_str(), ctx);
    }
};


template<>
struct std::formatter<strings::str> : std::formatter<std::string_view> {
    auto format(const strings::str& string, std::format_context& ctx) const {
        return std::formatter<std::string_view>::format(string.c_str(), ctx);
    }
};
#endif
