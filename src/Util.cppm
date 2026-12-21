export module Util;

import std;
export import Consts;

namespace Tilted::Util {

template <typename T, std::size_t... Dims> struct TableType {
    using type = T;
};

template <typename T, std::size_t First, std::size_t... Rest>
struct TableType<T, First, Rest...> {
    using type = std::array<typename TableType<T, Rest...>::type, First>;
};

export template <typename T, std::size_t... Dims>
using Table = typename TableType<T, Dims...>::type;

// splitmix64 (Vigna)
export class Random {
  public:
    constexpr Random(Hash seed = 0x9E3779B97F4A7C15ULL) : state(seed) {}

    constexpr Hash operator()() {
        Hash z = (state += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

  private:
    Hash state;
};

export template <typename T> struct Empty {};

export template <bool On, typename T>
using Conditional = std::conditional_t<On, T, Empty<T>>;

// Runs f.operator()<I>() for I = 0..N-1 in order: a loop whose index can be a
// template argument.
export template <std::size_t N, typename F> constexpr void staticFor(F &&f) {
    [&]<std::size_t... I>(std::index_sequence<I...>) {
        (f.template operator()<I>(), ...);
    }(std::make_index_sequence<N>{});
}

export template <typename F> consteval std::size_t maxOverVariants(F f) {
    std::size_t max = 0;
    staticFor<VARIANTS>([&]<std::size_t I>() {
        max = std::max(max, f.template operator()<static_cast<Variant>(I)>());
    });
    return max;
}

export template <typename T, std::size_t... N>
consteval auto join(const std::array<T, N> &...parts) {
    std::array<T, (N + ...)> out{};
    auto at = out.begin();
    ((at = std::ranges::copy(parts, at).out), ...);
    return out;
}

} // namespace Tilted::Util
