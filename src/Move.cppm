export module Move;

import std;
export import Variants;

export namespace Tilted {

template <Variant V> class Move {
  private:
    static constexpr std::size_t pieceWidth =
        std::bit_width(Ruleset<V>::Types - 1);
    static constexpr std::size_t victimWidth =
        std::bit_width(Ruleset<V>::Types);
    static constexpr std::size_t squareWidth =
        std::bit_width(Bits<V>::noSquare() - 1);

    static_assert((Ruleset<V>::Duck + Ruleset<V>::Spells +
                   Ruleset<V>::Gating) <= 1,
                  "a move has room for one second action");

    // Values the turn's second action can take: a duck square, a spell and its
    // square, or a gated piece.
    static constexpr std::size_t extras = [] -> std::size_t {
        if constexpr (Ruleset<V>::Duck)
            return Bits<V>::noSquare();
        else if constexpr (Ruleset<V>::Spells)
            return 1 + 2 * Bits<V>::noSquare();
        else if constexpr (Ruleset<V>::Gating)
            return 1 + Ruleset<V>::Drops.size();
        else
            return 1;
    }();
    static constexpr std::size_t extraWidth = std::bit_width(extras - 1);

    static constexpr std::size_t fromOffset = 0;
    static constexpr std::size_t toOffset = squareWidth;
    static constexpr std::size_t movingOffset = 2 * squareWidth;
    static constexpr std::size_t endingOffset = movingOffset + pieceWidth;
    static constexpr std::size_t victimOffset = endingOffset + pieceWidth;

    static constexpr std::size_t castlingBit = victimOffset + victimWidth;
    static constexpr std::size_t enPassantBit =
        castlingBit + Ruleset<V>::Castling;
    static constexpr std::size_t doublePushBit = enPassantBit + 1;
    static constexpr std::size_t dropBit =
        enPassantBit + 2 * Ruleset<V>::EnPassant;

    static constexpr std::size_t extraOffset =
        dropBit + !Ruleset<V>::Drops.empty();

    static_assert(extraOffset + extraWidth <= 8 * sizeof(std::uint32_t));

    static constexpr int pawn = IndexOf(Ruleset<V>::pieces, Piece::Pawn);

    constexpr std::uint32_t substring(std::size_t offset,
                                      std::size_t width) const {
        return (data >> offset) & ((std::uint32_t(1) << width) - 1);
    }

    constexpr Move with(std::size_t value, std::size_t offset) const {
        return Move{data | static_cast<std::uint32_t>(value) << offset};
    }

    constexpr std::size_t extra() const {
        return substring(extraOffset, extraWidth);
    }

  public:
    std::uint32_t data;

    Move() = default;
    constexpr explicit Move(std::uint32_t bits) : data(bits) {}

    static constexpr Move null() { return {}; }
    static constexpr Move invalid() { return Move{~std::uint32_t(0)}; }

    static constexpr Move promotion(Square from, Square to, int moving,
                                    int ending, int victim = -1) {
        return Move{0}
            .with(from, fromOffset)
            .with(to, toOffset)
            .with(moving, movingOffset)
            .with(ending, endingOffset)
            .with(victim + 1, victimOffset);
    }

    static constexpr Move normal(Square from, Square to, int moving,
                                 int victim = -1) {
        return promotion(from, to, moving, moving, victim);
    }

    static constexpr Move castle(Square from, Square to)
        requires(Ruleset<V>::Castling)
    {
        return normal(from, to, Ruleset<V>::Royal).with(1, castlingBit);
    }

    static constexpr Move enPassant(Square from, Square to)
        requires(Ruleset<V>::EnPassant)
    {
        return normal(from, to, pawn, pawn).with(1, enPassantBit);
    }
    static constexpr Move doublePush(Square from, Square to)
        requires(Ruleset<V>::EnPassant)
    {
        return normal(from, to, pawn).with(1, doublePushBit);
    }

    // from() is left at zero: a drop comes off no square.
    static constexpr Move drop(int dropped, Square to)
        requires(!Ruleset<V>::Drops.empty())
    {
        return normal(0, to, dropped).with(1, dropBit);
    }

    constexpr Move withDuck(Square s) const
        requires(Ruleset<V>::Duck)
    {
        return with(s, extraOffset);
    }

    constexpr Move withJump(Square s) const
        requires(Ruleset<V>::Spells)
    {
        return with(1 + s, extraOffset);
    }
    constexpr Move withFreeze(Square s) const
        requires(Ruleset<V>::Spells)
    {
        return with(1 + Bits<V>::noSquare() + s, extraOffset);
    }

    // `slot` indexes Ruleset<V>::Drops, as pockets do.
    constexpr Move withGate(int slot) const
        requires(Ruleset<V>::Gating)
    {
        return with(slot + 1, extraOffset);
    }

    constexpr Square from() const { return substring(fromOffset, squareWidth); }
    constexpr Square to() const { return substring(toOffset, squareWidth); }
    constexpr int moving() const { return substring(movingOffset, pieceWidth); }
    constexpr int ending() const { return substring(endingOffset, pieceWidth); }

    // Stored one up, so zero bits capture nothing and victim() reads -1.
    constexpr int victim() const {
        return static_cast<int>(substring(victimOffset, victimWidth)) - 1;
    }
    constexpr bool capturing() const {
        return substring(victimOffset, victimWidth);
    }

    constexpr bool castling() const
        requires(Ruleset<V>::Castling)
    {
        return substring(castlingBit, 1);
    }

    constexpr bool enPassant() const
        requires(Ruleset<V>::EnPassant)
    {
        return substring(enPassantBit, 1);
    }
    constexpr bool doublePush() const
        requires(Ruleset<V>::EnPassant)
    {
        return substring(doublePushBit, 1);
    }

    constexpr bool drop() const
        requires(!Ruleset<V>::Drops.empty())
    {
        return substring(dropBit, 1);
    }

    constexpr Square duck() const
        requires(Ruleset<V>::Duck)
    {
        return extra();
    }

    constexpr bool jumping() const
        requires(Ruleset<V>::Spells)
    {
        return extra() > 0 && extra() <= Bits<V>::noSquare();
    }
    constexpr bool freezing() const
        requires(Ruleset<V>::Spells)
    {
        return extra() > Bits<V>::noSquare();
    }
    constexpr Square spellSquare() const
        requires(Ruleset<V>::Spells)
    {
        return (extra() - 1) % Bits<V>::noSquare();
    }

    constexpr int gated() const
        requires(Ruleset<V>::Gating)
    {
        return static_cast<int>(extra()) - 1;
    }
};

} // namespace Tilted
