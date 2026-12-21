#pragma once

namespace Tilted::Attacks {

// P's capturing steps for side C as White sees them. Reversed, they find who
// attacks a square: a step turns around, its leg measured from the far end.
template <Piece P, bool Reverse, Color C> consteval auto stepsOf() {
    constexpr auto &steps = Movement<P>::steps;
    constexpr auto captures = static_cast<std::size_t>(
        std::ranges::count_if(steps, [](Step s) { return s.mode & Capture; }));
    std::array<Step, captures> leaps{};
    std::size_t k = 0;
    const int turn = C == White ? 1 : -1;
    for (const Step s : steps)
        if (s.mode & Capture) {
            const Step l{turn * s.ahead, s.aside, Capture, turn * s.legAhead,
                         s.legAside};
            const bool legged = s.legAhead || s.legAside;
            leaps[k++] = !Reverse ? l
                                  : Step{-l.ahead, -l.aside, Capture,
                                         legged ? l.legAhead - l.ahead : 0,
                                         legged ? l.legAside - l.aside : 0};
        }
    std::ranges::sort(leaps);
    return leaps;
}

// Rank 0 is Black's back rank, so a step ahead lowers the rank.
template <std::size_t M, std::size_t N>
constexpr Square shifted(Square s, int ahead, int aside) {
    const std::size_t cols = Bitboard<M, N>::innerCols();
    const int r = static_cast<int>(s / cols) - ahead;
    const int f = static_cast<int>(s % cols) + aside;
    if (r < 0 || r >= static_cast<int>(M) || f < 0 || f >= static_cast<int>(N))
        return Bitboard<M, N>::noSquare();
    return static_cast<Square>(r) * cols + static_cast<Square>(f);
}

template <auto Leaps>
inline constexpr auto Legs = [] {
    constexpr auto found = [] {
        std::array<std::pair<int, int>, Leaps.size()> legs{};
        std::size_t k = 0;
        for (const Step l : Leaps)
            if (const std::pair leg{l.legAhead, l.legAside};
                leg != std::pair{0, 0} &&
                std::ranges::find(legs.begin(), legs.begin() + k, leg) ==
                    legs.begin() + k)
                legs[k++] = leg;
        return std::pair{legs, k};
    }();
    std::array<std::pair<int, int>, found.second> legs{};
    std::ranges::copy_n(found.first.begin(), found.second, legs.begin());
    return legs;
}();

template <auto Leaps, std::size_t M, std::size_t N>
inline constexpr auto FreeLeaps = [] {
    using B = Bitboard<M, N>;
    std::array<B, B::noSquare()> table{};
    for (Square s = 0; s < B::noSquare(); ++s)
        for (const Step l : Leaps)
            if (const Square t = shifted<M, N>(s, l.ahead, l.aside);
                !l.legAhead && !l.legAside && s % B::innerCols() < N &&
                t != B::noSquare())
                table[s] |= B::squareToBitboard(t);
    return table;
}();

// Per square and leg: the leg's square, and where the leaps through it land.
// A leg off the board keeps nothing.
template <auto Leaps, std::size_t M, std::size_t N>
inline constexpr auto LeggedLeaps = [] {
    using B = Bitboard<M, N>;
    constexpr auto legs = Legs<Leaps>;
    std::array<std::array<std::pair<Square, B>, legs.size()>, B::noSquare()>
        table{};
    for (Square s = 0; s < B::noSquare(); ++s)
        for (std::size_t k = 0; k < legs.size(); ++k) {
            const Square leg = shifted<M, N>(s, legs[k].first, legs[k].second);
            if (s % B::innerCols() >= N || leg == B::noSquare())
                continue;
            table[s][k].first = leg;
            for (const Step l : Leaps)
                if (const Square t = shifted<M, N>(s, l.ahead, l.aside);
                    std::pair{l.legAhead, l.legAside} == legs[k] &&
                    t != B::noSquare())
                    table[s][k].second |= B::squareToBitboard(t);
        }
    return table;
}();

template <auto Leaps, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> leap(Square s, const Bitboard<M, N> &occ) {
    Bitboard<M, N> to{};
    if constexpr (std::ranges::any_of(
                      Leaps, [](Step l) { return !l.legAhead && !l.legAside; }))
        to = FreeLeaps<Leaps, M, N>[s];
    if constexpr (!Legs<Leaps>.empty())
        for (const auto &[leg, through] : LeggedLeaps<Leaps, M, N>[s])
            if (!occ.test(leg))
                to |= through;
    return to;
}

// Hyperbola quintessence on one line: the slider's ray in both directions,
// first blocker included. rankMirror flips the line so the negative ray falls
// out of the same subtract trick as the positive -- valid for files/diagonals.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> lineAttacks(const Bitboard<M, N> &slider,
                                     const Bitboard<M, N> &occ,
                                     const Bitboard<M, N> &mask) {
    const Bitboard<M, N> o = occ & mask;
    const Bitboard<M, N> up = o - (slider << 1);
    const Bitboard<M, N> down =
        (o.rankMirror() - (slider.rankMirror() << 1)).rankMirror();
    return (up ^ down) & mask;
}

// rankMirror can't reverse a rank, so the rank slides as one integer.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> rankAttacks(Square s, const Bitboard<M, N> &occ) {
    const std::uint64_t o = occ.rankBits(s);
    const std::uint64_t b = std::uint64_t(1)
                            << (s % Bitboard<M, N>::innerCols());
    const std::uint64_t east = o ^ (o - 2 * b);
    const std::uint64_t west = b - std::bit_floor((o & (b - 1)) | 1);
    return Bitboard<M, N>::fromRankBits(s, east | west);
}

// P's rays for side C as bits over the lines file, rank, diagonal (rank + file
// fixed) and anti-diagonal: 2L toward higher squares on line L, 2L + 1 lower.
template <Piece P, bool Reverse, Color C> consteval unsigned raysOf() {
    unsigned rays = 0;
    for (const Ray r : Movement<P>::rays) {
        const int turn = Reverse ? -1 : 1;
        const int dr = turn * (C == White ? -r.ahead : r.ahead);
        const int df = turn * r.aside;
        const int line = df == 0 ? 0 : dr == 0 ? 1 : dr == -df ? 2 : 3;
        rays |= 1u << (2 * line + (dr < 0 || (dr == 0 && df < 0)));
    }
    return rays;
}

template <unsigned Rays, std::size_t M, std::size_t N>
constexpr std::array<Bitboard<M, N>, 4> slide(Square s,
                                              const Bitboard<M, N> &occ) {
    const auto from = Bitboard<M, N>::squareToBitboard(s);
    std::array<Bitboard<M, N>, 4> lines{};
    if constexpr ((Rays & 0x03) != 0)
        lines[0] = lineAttacks(from, occ, Bitboard<M, N>::fileMask(s));
    if constexpr ((Rays & 0x0c) != 0)
        lines[1] = rankAttacks(s, occ);
    if constexpr ((Rays & 0x30) != 0)
        lines[2] = lineAttacks(from, occ, Bitboard<M, N>::diagonalMask(s));
    if constexpr ((Rays & 0xc0) != 0)
        lines[3] = lineAttacks(from, occ, Bitboard<M, N>::antiDiagonalMask(s));
    return lines;
}

// A ray one way along a line is the line's half above or below s.
template <unsigned Ways, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> halves(const Bitboard<M, N> &line,
                                const Bitboard<M, N> &above) {
    if constexpr (Ways == 3)
        return line;
    else if constexpr (Ways == 1)
        return line & above;
    else if constexpr (Ways == 2)
        return line & ~above;
    else
        return {};
}

template <unsigned Rays, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> along(Square s,
                               const std::array<Bitboard<M, N>, 4> &lines) {
    const Bitboard<M, N> above =
        Bitboard<M, N>{} - (Bitboard<M, N>::squareToBitboard(s) << 1);
    return halves<Rays & 3>(lines[0], above) |
           halves<(Rays >> 2) & 3>(lines[1], above) |
           halves<(Rays >> 4) & 3>(lines[2], above) |
           halves<(Rays >> 6) & 3>(lines[3], above);
}

template <Piece P, bool Reverse, Color C, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> reachAs(Square s, const Bitboard<M, N> &occ,
                                 const std::array<Bitboard<M, N>, 4> &lines) {
    return leap<stepsOf<P, Reverse, C>(), M, N>(s, occ) |
           along<raysOf<P, Reverse, C>()>(s, lines);
}

template <Piece P, bool Reverse, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> reach(Color c, Square s, const Bitboard<M, N> &occ,
                               const std::array<Bitboard<M, N>, 4> &lines) {
    if constexpr (stepsOf<P, Reverse, White>() ==
                      stepsOf<P, Reverse, Black>() &&
                  raysOf<P, Reverse, White>() == raysOf<P, Reverse, Black>())
        return reachAs<P, Reverse, White>(s, occ, lines);
    else
        return c == White ? reachAs<P, Reverse, White>(s, occ, lines)
                          : reachAs<P, Reverse, Black>(s, occ, lines);
}

template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PieceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occ) {
    constexpr unsigned rays =
        raysOf<P, false, White>() | raysOf<P, false, Black>();
    Bitboard<M, N> to = reach<P, false>(c, s, occ, slide<rays>(s, occ));
    if constexpr (Movement<P>::hops)
        to |= GrasshopperAttacks(s, occ);
    return to;
}

template <auto Pieces, std::size_t M, std::size_t N>
constexpr std::array<Bitboard<M, N>, 4>
LinesThrough(Square s, const Bitboard<M, N> &occ) {
    constexpr unsigned rays = [] {
        unsigned rays = 0;
        Util::staticFor<Pieces.size()>([&]<std::size_t I>() {
            rays |= raysOf<Pieces[I], true, White>() |
                    raysOf<Pieces[I], true, Black>();
        });
        return rays;
    }();
    return slide<rays>(s, occ);
}

template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N>
PieceAttackers(Color c, Square s, const Bitboard<M, N> &occ,
               const std::array<Bitboard<M, N>, 4> &lines,
               const Bitboard<M, N> &from) {
    if constexpr (Movement<P>::hops) {
        Bitboard<M, N> attackers{};
        for (Bitboard<M, N> b = from; !b.empty();) {
            const Square t = b.popLeastSquare();
            if (PieceAttacks<P>(c, t, occ).test(s))
                attackers |= Bitboard<M, N>::squareToBitboard(t);
        }
        return attackers;
    } else
        return reach<P, true>(c, s, occ, lines) & from;
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> GrasshopperAttacks(Square s,
                                            const Bitboard<M, N> &occ) {
    using B = Bitboard<M, N>;
    const B gen = B::squareToBitboard(s);
    const B above = B{} - (gen << 1); // bits strictly beyond the source
    const B file = lineAttacks(gen, occ, B::fileMask(s)) & occ;
    const B rank = rankAttacks(s, occ) & occ; // rank needs the non-mirror slide
    const B diag = lineAttacks(gen, occ, B::diagonalMask(s)) & occ;
    const B anti = lineAttacks(gen, occ, B::antiDiagonalMask(s)) & occ;
    return (file & above).south() | (file & ~above).north() |
           (rank & above).east() | (rank & ~above).west() |
           (diag & above).southWest() | (diag & ~above).northEast() |
           (anti & above).southEast() | (anti & ~above).northWest();
}

} // namespace Tilted::Attacks
