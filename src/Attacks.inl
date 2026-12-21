#pragma once

namespace Tilted::Attacks {

// Build a leaper table
template <std::size_t M, std::size_t N, typename Step>
constexpr auto MakeLeaperTable(Step step) {
    std::array<Bitboard<M, N>, Bitboard<M, N>::noSquare()> table{};
    for (std::size_t r = 0; r < M; ++r)
        for (std::size_t f = 0; f < N; ++f) {
            const Square s = r * Bitboard<M, N>::innerCols() + f;
            table[s] = step(Bitboard<M, N>::squareToBitboard(s));
        }
    return table;
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> WazirAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.north() | b.south() | b.east() | b.west();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> FerzAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.northEast() | b.northWest() | b.southEast() |
                   b.southWest();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> DabbabaAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.north().north() | b.south().south() | b.east().east() |
                   b.west().west();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> AlfilAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.northEast().northEast() | b.northWest().northWest() |
                   b.southEast().southEast() | b.southWest().southWest();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> KnightAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.north().north().east() | b.north().north().west() |
                   b.south().south().east() | b.south().south().west() |
                   b.east().east().north() | b.east().east().south() |
                   b.west().west().north() | b.west().west().south();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> CamelAttacks(Square s) {
    static constexpr auto table =
        MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
            return b.north().north().north().east() |
                   b.north().north().north().west() |
                   b.south().south().south().east() |
                   b.south().south().south().west() |
                   b.east().east().east().north() |
                   b.east().east().east().south() |
                   b.west().west().west().north() |
                   b.west().west().west().south();
        });
    return table[s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PawnAttacks(Color c, Square s) {
    static constexpr std::array<
        std::array<Bitboard<M, N>, M * Bitboard<M, N>::innerCols()>, 2>
        table = {
            MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
                return b.southEast() | b.southWest();
            }),
            MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
                return b.northEast() | b.northWest();
            }),
        };
    return table[c][s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> ShogiPawnAttacks(Color c, Square s) {
    static constexpr std::array<
        std::array<Bitboard<M, N>, M * Bitboard<M, N>::innerCols()>, 2>
        table = {
            MakeLeaperTable<M, N>(
                [](const Bitboard<M, N> &b) { return b.south(); }),
            MakeLeaperTable<M, N>(
                [](const Bitboard<M, N> &b) { return b.north(); }),
        };
    return table[c][s];
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> ShogiKnightAttacks(Color c, Square s) {
    static constexpr std::array<
        std::array<Bitboard<M, N>, M * Bitboard<M, N>::innerCols()>, 2>
        table = {
            MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
                return b.south().south().east() | b.south().south().west();
            }),
            MakeLeaperTable<M, N>([](const Bitboard<M, N> &b) {
                return b.north().north().east() | b.north().north().west();
            }),
        };
    return table[c][s];
}

// Hyperbola quintessence on one line: the slider's ray in both directions,
// first blocker included. rankMirror flips the line so the negative ray falls
// out of the same subtract trick as the positive -- valid for files/diagonals.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> LineAttacks(const Bitboard<M, N> &slider,
                                     const Bitboard<M, N> &occ,
                                     const Bitboard<M, N> &mask) {
    const Bitboard<M, N> o = occ & mask;
    const Bitboard<M, N> up = o - (slider << 1);
    const Bitboard<M, N> down =
        (o.rankMirror() - (slider.rankMirror() << 1)).rankMirror();
    return (up ^ down) & mask;
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> BishopAttacks(Square s, const Bitboard<M, N> &occ) {
    const Bitboard<M, N> slider = Bitboard<M, N>::squareToBitboard(s);
    return LineAttacks(slider, occ, Bitboard<M, N>::diagonalMask(s)) |
           LineAttacks(slider, occ, Bitboard<M, N>::antiDiagonalMask(s));
}

// rankMirror can't reverse a rank, so the rank slides as one integer.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> RankAttacks(Square s, const Bitboard<M, N> &occ) {
    const std::uint64_t o = occ.rankBits(s);
    const std::uint64_t b = std::uint64_t(1)
                            << (s % Bitboard<M, N>::innerCols());
    const std::uint64_t east = o ^ (o - 2 * b);
    const std::uint64_t west = b - std::bit_floor((o & (b - 1)) | 1);
    return Bitboard<M, N>::fromRankBits(s, east | west);
}

template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> RookAttacks(Square s, const Bitboard<M, N> &occ) {
    const Bitboard<M, N> slider = Bitboard<M, N>::squareToBitboard(s);
    return LineAttacks(slider, occ, Bitboard<M, N>::fileMask(s)) |
           RankAttacks(s, occ);
}

// Lance
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> LanceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occ) {
    const Bitboard<M, N> slider = Bitboard<M, N>::squareToBitboard(s);
    const Bitboard<M, N> above = Bitboard<M, N>{} - (slider << 1); // south of s
    return LineAttacks(slider, occ, Bitboard<M, N>::fileMask(s)) &
           (c == White ? ~above : above);
}

// Xiangqi horse
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> XiangqiHorseAttacks(Square s,
                                             const Bitboard<M, N> &occ) {
    const Bitboard<M, N> legs = WazirAttacks<M, N>(s) & occ;
    const Bitboard<M, N> blocked = legs.northEast() | legs.northWest() |
                                   legs.southEast() | legs.southWest();
    return KnightAttacks<M, N>(s) & ~blocked;
}

// Grasshopper
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> GrasshopperAttacks(Square s,
                                            const Bitboard<M, N> &occ) {
    using B = Bitboard<M, N>;
    const B gen = B::squareToBitboard(s);
    const B above = B{} - (gen << 1); // bits strictly beyond the source
    const B file = LineAttacks(gen, occ, B::fileMask(s)) & occ;
    const B rank = RankAttacks(s, occ) & occ; // rank needs the non-mirror slide
    const B diag = LineAttacks(gen, occ, B::diagonalMask(s)) & occ;
    const B anti = LineAttacks(gen, occ, B::antiDiagonalMask(s)) & occ;
    return (file & above).south() | (file & ~above).north() |
           (rank & above).east() | (rank & ~above).west() |
           (diag & above).southWest() | (diag & ~above).northEast() |
           (anti & above).southEast() | (anti & ~above).northWest();
}

// Value-dependent, so the trailing else's static_assert fires only if an
// unhandled piece is actually instantiated (not for every handled one).
template <Piece> constexpr bool unhandledPiece = false;

// Compile-time dispatch.
template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PieceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occ) {
    // Standard pieces.
    if constexpr (P == Piece::Pawn)
        return PawnAttacks<M, N>(c, s);
    else if constexpr (P == Piece::Knight)
        return KnightAttacks<M, N>(s);
    else if constexpr (P == Piece::Bishop)
        return BishopAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::Rook)
        return RookAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::Queen)
        return BishopAttacks<M, N>(s, occ) | RookAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::King)
        return WazirAttacks<M, N>(s) | FerzAttacks<M, N>(s);
    // Shogi pieces.
    else if constexpr (P == Piece::ShogiPawn)
        return ShogiPawnAttacks<M, N>(c, s);
    else if constexpr (P == Piece::StoneGeneral || P == Piece::SidePawn)
        return PawnAttacks<M, N>(c, s);
    else if constexpr (P == Piece::Lance)
        return LanceAttacks<M, N>(c, s, occ);
    else if constexpr (P == Piece::ShogiKnight)
        return ShogiKnightAttacks<M, N>(c, s);
    else if constexpr (P == Piece::Silver)
        return FerzAttacks<M, N>(s) | ShogiPawnAttacks<M, N>(c, s);
    else if constexpr (P == Piece::Gold)
        return WazirAttacks<M, N>(s) | PawnAttacks<M, N>(c, s);
    else if constexpr (P == Piece::Horse)
        return BishopAttacks<M, N>(s, occ) | WazirAttacks<M, N>(s);
    else if constexpr (P == Piece::Dragon)
        return RookAttacks<M, N>(s, occ) | FerzAttacks<M, N>(s);
    // Fairy pieces (ascending value).
    else if constexpr (P == Piece::Alfil)
        return AlfilAttacks<M, N>(s);
    else if constexpr (P == Piece::Dabbaba)
        return DabbabaAttacks<M, N>(s);
    else if constexpr (P == Piece::Ferz)
        return FerzAttacks<M, N>(s);
    else if constexpr (P == Piece::Wazir)
        return WazirAttacks<M, N>(s);
    else if constexpr (P == Piece::Camel)
        return CamelAttacks<M, N>(s);
    else if constexpr (P == Piece::Grasshopper)
        return GrasshopperAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::XiangqiHorse)
        return XiangqiHorseAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::Wildebeest)
        return KnightAttacks<M, N>(s) | CamelAttacks<M, N>(s);
    else if constexpr (P == Piece::ParadigmDragon)
        return BishopAttacks<M, N>(s, occ) | XiangqiHorseAttacks<M, N>(s, occ);
    else if constexpr (P == Piece::General)
        return WazirAttacks<M, N>(s) | FerzAttacks<M, N>(s) |
               KnightAttacks<M, N>(s);
    else if constexpr (P == Piece::Archbishop)
        return BishopAttacks<M, N>(s, occ) | KnightAttacks<M, N>(s);
    else if constexpr (P == Piece::Chancellor)
        return RookAttacks<M, N>(s, occ) | KnightAttacks<M, N>(s);
    else if constexpr (P == Piece::Amazon)
        return BishopAttacks<M, N>(s, occ) | RookAttacks<M, N>(s, occ) |
               KnightAttacks<M, N>(s);
    else
        static_assert(unhandledPiece<P>, "unhandled piece");
}

} // namespace Tilted::Attacks
