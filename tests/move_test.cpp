// Move tests. The bit schema is private, so every word here is built from an
// independent hand reference -- field widths re-derived from the variant's
// board and piece count, victim stored one up, then flags in the order
// castling, enPassant, doublePush, drop, then the turn's second action.
#include <cstddef>
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

import Move;
import Bitboard; // to anchor the hand-derived widths against the real geometry

using Tilted::Bits;
using Tilted::indexOf;
using Tilted::Move;
using Tilted::Piece;
using Tilted::Ruleset;
using Tilted::Square;
using Tilted::Variant;

// Chess: 64 squares -> 6-bit squares, 6 piece types -> 3-bit pieces. Both
// static_asserts fail if the geometry moves out from under the layout below.
namespace chess {
static_assert(Bits<Variant::Chess>::noSquare() == 64);
static_assert(Ruleset<Variant::Chess>::Types == 6);

constexpr std::size_t sq = 6, pc = 3;
constexpr std::size_t fromBit = 0, toBit = sq, movingBit = 2 * sq;
constexpr std::size_t endingBit = movingBit + pc, victimBit = endingBit + pc;
constexpr std::size_t castlingBit = victimBit + pc;     // 21
constexpr std::size_t enPassantBit = castlingBit + 1;   // 22
constexpr std::size_t doublePushBit = enPassantBit + 1; // 23

constexpr int PAWN = indexOf(Ruleset<Variant::Chess>::pieces, Piece::Pawn);
constexpr int ROOK = indexOf(Ruleset<Variant::Chess>::pieces, Piece::Rook);
constexpr int QUEEN = indexOf(Ruleset<Variant::Chess>::pieces, Piece::Queen);
} // namespace chess

// e7e5: mover and ending piece agree, nothing captured, double push set.
TEST(MoveTest, DecodesAQuietDoublePush) {
    using namespace chess;
    const Move<Variant::Chess> m{
        (12u << fromBit) | (28u << toBit) | (std::uint32_t(PAWN) << movingBit) |
        (std::uint32_t(PAWN) << endingBit) | (1u << doublePushBit)};

    EXPECT_EQ(Bits<Variant::Chess>::squareToAlgebraic(m.from()), "e7");
    EXPECT_EQ(Bits<Variant::Chess>::squareToAlgebraic(m.to()), "e5");
    EXPECT_EQ(m.moving(), PAWN);
    EXPECT_EQ(m.ending(), PAWN);
    EXPECT_FALSE(m.capturing());
    EXPECT_EQ(m.victim(), -1);
    EXPECT_TRUE(m.doublePush());
    EXPECT_FALSE(m.enPassant());
    EXPECT_FALSE(m.castling());
}

// axb8=Q taking a rook: ending differs from moving, and victim carries the
// captured type so unmake needs nothing else.
TEST(MoveTest, DecodesAPromotionCapture) {
    using namespace chess;
    const Move<Variant::Chess> m{(8u << fromBit) | (1u << toBit) |
                                 (std::uint32_t(PAWN) << movingBit) |
                                 (std::uint32_t(QUEEN) << endingBit) |
                                 (std::uint32_t(ROOK + 1) << victimBit)};

    EXPECT_EQ(Bits<Variant::Chess>::squareToAlgebraic(m.from()), "a7");
    EXPECT_EQ(Bits<Variant::Chess>::squareToAlgebraic(m.to()), "b8");
    EXPECT_EQ(m.moving(), PAWN);
    EXPECT_EQ(m.ending(), QUEEN);
    EXPECT_EQ(m.victim(), ROOK);
    EXPECT_TRUE(m.capturing());
}

// Antichess drops castling, so every flag above it slides down one bit:
// the word that means "castling" in Chess means "en passant" here.
TEST(MoveTest, FlagsPackDownWhenTheRulesetOmitsOne) {
    static_assert(!Ruleset<Variant::Antichess>::Castling);
    static_assert(Ruleset<Variant::Antichess>::EnPassant);

    const Move<Variant::Antichess> a{1u | (1u << chess::castlingBit)};
    EXPECT_TRUE(a.enPassant()) << "castling's bit is en passant without it";
    EXPECT_FALSE(a.doublePush());
    EXPECT_FALSE(a.capturing());

    const Move<Variant::Chess> c{1u | (1u << chess::castlingBit)};
    EXPECT_TRUE(c.castling());
    EXPECT_FALSE(c.enPassant());
}

// XXL has the widest fields: 224 padded squares and 11 types.
TEST(MoveTest, XXLDecodesItsWideFields) {
    static_assert(Bits<Variant::XXL>::noSquare() == 224);
    static_assert(Ruleset<Variant::XXL>::Types == 11);

    constexpr std::size_t sq = 8, pc = 4;
    constexpr std::size_t victimBit = 2 * sq + 2 * pc;        // 24
    constexpr std::size_t doublePushBit = victimBit + pc + 2; // 30
    constexpr int AMAZON =
        indexOf(Ruleset<Variant::XXL>::pieces, Piece::Amazon);

    const Move<Variant::XXL> m{
        221u | (13u << sq) | (std::uint32_t(AMAZON) << (2 * sq)) |
        (std::uint32_t(AMAZON + 1) << victimBit) | (1u << doublePushBit)};

    EXPECT_EQ(m.from(), 221u) << "the largest real XXL square";
    EXPECT_EQ(m.to(), 13u);
    EXPECT_EQ(m.moving(), AMAZON);
    EXPECT_EQ(m.victim(), AMAZON);
    EXPECT_TRUE(m.capturing());
    EXPECT_TRUE(m.doublePush());
    EXPECT_FALSE(m.enPassant());
}

// The duck square is a whole square field stacked above the flags, not a flag.
TEST(MoveTest, DuckSquareSitsAboveTheFlags) {
    const Move<Variant::Duck> m{3u | (40u << 24)};
    EXPECT_EQ(m.from(), 3u);
    EXPECT_EQ(m.duck(), 40u);
    EXPECT_EQ(Move<Variant::Duck>::normal(3, 0, 0).withDuck(40).data, m.data);
}

// Spell is the one layout to fill all 32 bits: the last freeze square lands on
// bit 31 and must survive the shift.
TEST(MoveTest, SpellFillsAllThirtyTwoBits) {
    using M = Move<Variant::Spell>;
    const M base = M::normal(12, 28, chess::PAWN, chess::QUEEN);
    EXPECT_FALSE(base.jumping());
    EXPECT_FALSE(base.freezing());

    for (Square s = 0; s < 64; ++s) {
        const M jump = base.withJump(s), freeze = base.withFreeze(s);
        EXPECT_EQ(jump.data, base.data | std::uint32_t(1 + s) << 24);
        EXPECT_EQ(freeze.data, base.data | std::uint32_t(65 + s) << 24);
        EXPECT_TRUE(jump.jumping() && !jump.freezing());
        EXPECT_TRUE(freeze.freezing() && !freeze.jumping());
        EXPECT_EQ(jump.spellSquare(), s);
        EXPECT_EQ(freeze.spellSquare(), s);
        EXPECT_EQ(freeze.victim(), chess::QUEEN) << "the move is untouched";
    }
    EXPECT_EQ(base.withFreeze(63).data >> 31, 1u);
}

TEST(MoveTest, SeirawanNamesThePieceItGates) {
    using M = Move<Variant::Seirawan>;
    const M base = M::normal(57, 42, 1);
    EXPECT_EQ(base.gated(), -1);
    EXPECT_EQ(base.withGate(0).gated(), 0) << "the hawk";
    EXPECT_EQ(base.withGate(1).gated(), 1) << "the elephant";
    EXPECT_EQ(base.withGate(1).to(), 42u);
}

// Each builder against the hand layout, so the two cannot drift together.
TEST(MoveTest, BuildersMatchTheHandLayout) {
    using namespace chess;
    using M = Move<Variant::Chess>;
    constexpr int KING = indexOf(Ruleset<Variant::Chess>::pieces, Piece::King);
    const auto word = [](Square from, Square to, int moving, int ending,
                         int victim) {
        return std::uint32_t(from) | std::uint32_t(to) << toBit |
               std::uint32_t(moving) << movingBit |
               std::uint32_t(ending) << endingBit |
               std::uint32_t(victim + 1) << victimBit;
    };

    EXPECT_EQ(M::normal(0, 7, ROOK).data, word(0, 7, ROOK, ROOK, -1));
    EXPECT_EQ(M::normal(0, 7, ROOK, PAWN).data, word(0, 7, ROOK, ROOK, PAWN));
    EXPECT_EQ(M::promotion(8, 0, PAWN, QUEEN).data,
              word(8, 0, PAWN, QUEEN, -1));
    EXPECT_EQ(M::promotion(8, 1, PAWN, QUEEN, ROOK).data,
              word(8, 1, PAWN, QUEEN, ROOK));
    EXPECT_EQ(M::castle(60, 62).data,
              word(60, 62, KING, KING, -1) | 1u << castlingBit);
    EXPECT_EQ(M::enPassant(27, 20).data,
              word(27, 20, PAWN, PAWN, PAWN) | 1u << enPassantBit);
    EXPECT_EQ(M::doublePush(52, 36).data,
              word(52, 36, PAWN, PAWN, -1) | 1u << doublePushBit);
}

// Capturing the first piece type is the case zero bits could be mistaken for.
TEST(MoveTest, CapturingAPawnIsNotCapturingNothing) {
    using M = Move<Variant::Chess>;
    static_assert(chess::PAWN == 0);
    EXPECT_FALSE(M::normal(0, 7, chess::ROOK).capturing());
    EXPECT_TRUE(M::normal(0, 7, chess::ROOK, chess::PAWN).capturing());
    EXPECT_EQ(M::normal(0, 7, chess::ROOK, chess::PAWN).victim(), chess::PAWN);
}

TEST(MoveTest, DropsCarryThePieceAndSquare) {
    using M = Move<Variant::Crazyhouse>;
    const M m = M::drop(chess::QUEEN, 35);
    EXPECT_TRUE(m.drop());
    EXPECT_EQ(m.moving(), chess::QUEEN);
    EXPECT_EQ(m.ending(), chess::QUEEN);
    EXPECT_EQ(m.to(), 35u);
    EXPECT_FALSE(m.capturing());
}

// Cloister has exactly one piece type, so moving and ending are zero-width and
// must read 0, not garbage. victim still needs a bit to say "nothing".
TEST(MoveTest, CloisterHasZeroWidthPieceFields) {
    static_assert(Ruleset<Variant::Cloister>::Types == 1);

    const Move<Variant::Cloister> m{5u | (9u << 6) | (1u << 12) | (1u << 13)};
    EXPECT_EQ(m.from(), 5u);
    EXPECT_EQ(m.to(), 9u);
    EXPECT_EQ(m.moving(), 0);
    EXPECT_EQ(m.ending(), 0);
    EXPECT_EQ(m.victim(), 0);
    EXPECT_TRUE(m.capturing());
    EXPECT_TRUE(m.drop()) << "drop follows victim directly here";

    EXPECT_FALSE(Move<Variant::Cloister>::normal(5, 9, 0).capturing());
    EXPECT_FALSE(Move<Variant::Cloister>::drop(0, 9).capturing());
}

// null() is from == to, which no real move is; invalid() is all ones, which no
// real move reaches because its piece index is out of range.
TEST(MoveTest, SentinelsAreUnreachableAsRealMoves) {
    const auto none = Move<Variant::Chess>::null();
    EXPECT_EQ(none.data, 0u);
    EXPECT_EQ(none.from(), none.to());
    EXPECT_FALSE(none.capturing());

    const auto bad = Move<Variant::Chess>::invalid();
    EXPECT_EQ(bad.data, ~std::uint32_t(0));
    EXPECT_EQ(bad.moving(), 7) << "7 is not a legal Chess type index";
    EXPECT_GE(bad.moving(), static_cast<int>(Ruleset<Variant::Chess>::Types));
}

// Accessors are constexpr, so a Move is usable in a constant expression.
TEST(MoveTest, DecodesAtCompileTime) {
    static_assert(Move<Variant::Chess>{28u << chess::toBit}.to() == 28);
    static_assert(Move<Variant::Chess>{0}.from() == 0);
    SUCCEED();
}

// The requires-clauses are part of the interface: a variant without a rule must
// not offer its accessor at all.
template <class M>
concept HasCastling = requires(const M m) { m.castling(); };
template <class M>
concept HasDrop = requires(const M m) { m.drop(); };
template <class M>
concept HasDuck = requires(const M m) { m.duck(); };

TEST(MoveTest, AccessorsExistOnlyWhereTheRuleDoes) {
    static_assert(HasCastling<Move<Variant::Chess>>);
    static_assert(!HasCastling<Move<Variant::Antichess>>);

    static_assert(HasDrop<Move<Variant::Crazyhouse>>);
    static_assert(!HasDrop<Move<Variant::Chess>>);

    static_assert(HasDuck<Move<Variant::Duck>>);
    static_assert(!HasDuck<Move<Variant::Chess>>);
    SUCCEED();
}
