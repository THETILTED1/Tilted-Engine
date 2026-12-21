export module Position;

import std;
export import Variants;
export import Attacks;
export import Move;
export import Util;

export namespace Tilted {

struct CastleSide {
    Square rookHome, kingTo, rookTo;
};

template <Variant V> struct Castles {
    std::array<std::uint8_t, MAX_HISTORY_LEN>
        castleRights; // last 4 bits q k Q K

    std::array<Square, 2> kingFrom, kingRookFrom, queenRookFrom;

    // One castling letter's squares, in castleRights' bit order (K, Q, k, q).
    // The rook lands beside the king, on the side away from its home.
    static consteval CastleSide castleSide(std::size_t slot);

    // Indexed by Color, so Black's slots come first.
    static constexpr std::array<CastleSide, 2> kingSide{castleSide(2),
                                                        castleSide(0)};
    static constexpr std::array<CastleSide, 2> queenSide{castleSide(3),
                                                         castleSide(1)};

    std::array<Bits<V>, 2> kingSafeMask;
    std::array<Bits<V>, 2> queenSafeMask;

    std::array<Bits<V>, 2> kingOccMask;
    std::array<Bits<V>, 2> queenOccMask;

    std::array<std::uint8_t, Bits<V>::noSquare()> rightsChange;

    std::uint8_t rights(const Color &c) {
        return std::uint8_t(0b11 << (2 * (White - c)));
    }

    // A king or rook on noSquare() drops the rights it would have held.
    void arrangeCastling(const std::array<Square, 2> &kings,
                         const std::array<Square, 2> &kingRooks,
                         const std::array<Square, 2> &queenRooks);
};

template <Variant V>
consteval CastleSide Castles<V>::castleSide(std::size_t slot) {
    if constexpr (Ruleset<V>::CastleSquares.empty()) {
        const Square back =
            slot < 2 ? (Bits<V>::ranks() - 1) * Bits<V>::innerCols() : 0;
        const Square edge = back + Bits<V>::cols() - 1;
        return slot % 2 == 0 ? CastleSide{edge, edge - 1, edge - 2}
                             : CastleSide{back, back + 2, back + 3};
    } else {
        const Castle given = Ruleset<V>::CastleSquares[slot];
        const Square home = Bits<V>::fromAlgebraic({given.rook}).leastSquare();
        const Square king = Bits<V>::fromAlgebraic({given.king}).leastSquare();
        return {home, king, home > king ? king - 1 : king + 1};
    }
}

template <Variant V>
    requires(Ruleset<V>::Supported)
class Position {
  public:
    Position() = default;

    std::array<Bits<V>, Ruleset<V>::Types> pieces{};
    std::array<Bits<V>, 2> sides{};
    Color toMove;

    std::array<Hash, MAX_HISTORY_LEN> hashes;
    std::array<int, MAX_HISTORY_LEN> halfMoves;
    std::array<Move<V>, MAX_HISTORY_LEN> plays;

    int clock;
    // The game's ply at clock 0, from the FEN's move number and side to move.
    int firstPly;

    [[no_unique_address]] Util::Conditional<Ruleset<V>::Checky != 0,
                                            std::array<int, 2>> checks;
    [[no_unique_address]] Util::Conditional<
        !Ruleset<V>::Drops.empty(),
        Util::Table<int, 2, Ruleset<V>::Drops.size()>> pockets;
    [[no_unique_address]] Util::Conditional<Ruleset<V>::Bricks, Bits<V>> bricks;
    [[no_unique_address]] Util::Conditional<Ruleset<V>::VictoryPoints != 0,
                                            std::array<int, 2>> points;
    [[no_unique_address]] Util::Conditional<
        Ruleset<V>::EnPassant, std::array<Square, MAX_HISTORY_LEN>> enPassant;
    [[no_unique_address]] Util::Conditional<Ruleset<V>::Castling, Castles<V>>
        castles;

    int pieceAt(const Square &) const;

    Bits<V> isAttacked(const Square &, const Color &) const;

    Bits<V> those(const Color &c, const int &type) const {
        return pieces[type] & sides[c];
    }
    Bits<V> any(const int &type) const { return pieces[type]; }

    // Union over every slot holding one of Ps, chosen at compile time; a type
    // in two slots (Behind the Mirror's kings) counts in both.
    template <auto Ps> Bits<V> anyOf() const {
        Bits<V> result{};
        Util::StaticFor<Ruleset<V>::Types>([&]<std::size_t T>() {
            if constexpr (std::ranges::contains(Ps, Ruleset<V>::pieces[T]))
                result |= pieces[T];
        });
        return result;
    }
    Bits<V> side(const Color &c) const { return sides[c]; }
    Bits<V> occupied() const { return sides[Black] | sides[White]; }

    int sinceReset() const { return halfMoves[clock]; }
    int fullMove() const { return (firstPly + clock) / 2 + 1; }
    Hash thisHash() const { return hashes[clock]; }
    Move<V> lastPlayed() const { return plays[clock]; }

    // A 960 GUI reads a castle as king-takes-rook.
    std::string moveUCI(const Move<V> &, bool chess960 = false) const;

    void readFen(std::string_view);
    std::string makeFen() const;

    // The rook K or Q names, as X-FEN reads them: the first met walking from
    // the side's rook home toward the king, else the home itself.
    Square castlingRook(const Color &, bool kingside, Square king) const
        requires(Ruleset<V>::Castling);
    std::string castleString(std::uint8_t mask) const
        requires(Ruleset<V>::Castling);

    void empty();
    void setStartPos();

    void print();

    void beginZobrist();
    int repetitions(int ply = 0) const;

    void forget();

    void makeMove(const Move<V> &);
    void unmakeMove();

    void passMove();
    void unpassMove();

    Bits<V> isChecked(const Color &) const
        requires(Ruleset<V>::Royal >= 0);

    bool insufficient() const
        requires(Ruleset<V>::Insufficient != 0);

    bool onHill(const Color &) const
        requires(!Ruleset<V>::Hill.empty());

    int thisPassant() const
        requires(Ruleset<V>::EnPassant)
    {
        return enPassant[clock];
    }

    bool onlyPawns() const
        requires(IndexOf(Ruleset<V>::pieces, Piece::Pawn) >= 0);
};

} // namespace Tilted
