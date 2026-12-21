// Attack-generation tests: each piece's attacks are cross-checked against an
// independent brute-force ray/leg walk over empty, full, and Util::Random
// occupancies at every square, for both sides, across single- and multi-word
// boards.
#include <array>
#include <bit>
#include <cstddef>
#include <initializer_list>
#include <string_view>

#include <gtest/gtest.h>

import Attacks; // re-exports Bitboard + Consts
import Util;

using Tilted::Bitboard;
using Tilted::Black;
using Tilted::Color;
using Tilted::Piece;
using Tilted::Square;
using Tilted::White;
using Tilted::Util::Random;
namespace A = Tilted::Attacks;

#include "board_types.hpp"

template <class BB> class AttacksTest : public ::testing::Test {};

TYPED_TEST_SUITE(AttacksTest, Boards);

// A pseudo-random occupancy from the engine's splitmix64 device.
template <class BB> BB randomOccupancy(Random &rng) {
    using G = Geo<BB>;
    BB occ;
    for (std::size_t r = 0; r < G::M; ++r)
        for (std::size_t f = 0; f < G::N; ++f)
            if (rng() & 1)
                occ.toggle(G::bitOf(r, f));
    return occ;
}

// Compare an attack function against its brute-force reference over empty,
// full, and several random occupancies at every square, for both sides.
// `attack(c, s, occ)` deduces the board size from occ; `reference(c, r, f,
// occ)` walks the geometry directly.
template <class BB, class Attack, class Reference>
void expectMatches(Attack attack, Reference reference) {
    using G = Geo<BB>;
    Random rng{0x9E3779B97F4A7C15ULL};
    const BB occs[] = {BB{}, ~BB{}, randomOccupancy<BB>(rng),
                       randomOccupancy<BB>(rng), randomOccupancy<BB>(rng)};
    for (const Color c : {Black, White})
        for (const BB &occ : occs)
            for (std::size_t r = 0; r < G::M; ++r)
                for (std::size_t f = 0; f < G::N; ++f) {
                    const Square s = G::bitOf(r, f);
                    EXPECT_EQ(attack(c, s, occ), reference(c, r, f, occ))
                        << "c=" << c << " r=" << r << " f=" << f;
                }
}

// P's attacks against a reference blind to the side.
template <Piece P, class BB, class Reference>
void expectPiece(Reference reference) {
    expectMatches<BB>([](Color c, Square s,
                         const BB &o) { return A::PieceAttacks<P>(c, s, o); },
                      [&](Color, std::size_t r, std::size_t f, const BB &o) {
                          return reference(r, f, o);
                      });
}

// Brute-force diagonal ray walk from (r,f), first blocker included.
template <class BB> BB bishopRef(std::size_t r, std::size_t f, const BB &occ) {
    using G = Geo<BB>;
    constexpr int dirs[4][2] = {{-1, 1}, {-1, -1}, {1, 1}, {1, -1}};
    BB out;
    for (const auto &d : dirs) {
        int rr = static_cast<int>(r), ff = static_cast<int>(f);
        for (;;) {
            rr += d[0];
            ff += d[1];
            if (rr < 0 || rr >= static_cast<int>(G::M) || ff < 0 ||
                ff >= static_cast<int>(G::N))
                break;
            const Square sq = G::bitOf(static_cast<std::size_t>(rr),
                                       static_cast<std::size_t>(ff));
            out.toggle(sq);
            if (occ.test(sq))
                break;
        }
    }
    return out;
}

// Brute-force orthogonal ray walk from (r,f), first blocker included.
template <class BB> BB rookRef(std::size_t r, std::size_t f, const BB &occ) {
    using G = Geo<BB>;
    constexpr int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    BB out;
    for (const auto &d : dirs) {
        int rr = static_cast<int>(r), ff = static_cast<int>(f);
        for (;;) {
            rr += d[0];
            ff += d[1];
            if (rr < 0 || rr >= static_cast<int>(G::M) || ff < 0 ||
                ff >= static_cast<int>(G::N))
                break;
            const Square sq = G::bitOf(static_cast<std::size_t>(rr),
                                       static_cast<std::size_t>(ff));
            out.toggle(sq);
            if (occ.test(sq))
                break;
        }
    }
    return out;
}

// Brute-force Xiangqi horse: a knight move is legal only if the orthogonal leg
// square (one step toward the target's magnitude-2 axis) is empty.
template <class BB>
BB xiangqiHorseRef(std::size_t r, std::size_t f, const BB &occ) {
    using G = Geo<BB>;
    constexpr int moves[8][2] = {{-2, -1}, {-2, 1}, {2, -1}, {2, 1},
                                 {-1, -2}, {-1, 2}, {1, -2}, {1, 2}};
    BB out;
    for (const auto &m : moves) {
        const int tr = static_cast<int>(r) + m[0];
        const int tf = static_cast<int>(f) + m[1];
        if (tr < 0 || tr >= static_cast<int>(G::M) || tf < 0 ||
            tf >= static_cast<int>(G::N))
            continue;
        int lr = static_cast<int>(r), lf = static_cast<int>(f);
        lr += (m[0] == 2) - (m[0] == -2);
        lf += (m[1] == 2) - (m[1] == -2);
        const Square leg = G::bitOf(static_cast<std::size_t>(lr),
                                    static_cast<std::size_t>(lf));
        if (occ.test(leg))
            continue; // hobbled
        out.toggle(G::bitOf(static_cast<std::size_t>(tr),
                            static_cast<std::size_t>(tf)));
    }
    return out;
}

// Brute-force grasshopper: along each of the 8 queen directions, find the first
// occupied square (the hurdle) and land on the square just beyond it.
template <class BB>
BB grasshopperRef(std::size_t r, std::size_t f, const BB &occ) {
    using G = Geo<BB>;
    constexpr int dirs[8][2] = {{-1, 0},  {1, 0},  {0, -1}, {0, 1},
                                {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
    BB out;
    for (const auto &d : dirs) {
        int rr = static_cast<int>(r), ff = static_cast<int>(f);
        bool found = false;
        while (true) {
            rr += d[0];
            ff += d[1];
            if (rr < 0 || rr >= static_cast<int>(G::M) || ff < 0 ||
                ff >= static_cast<int>(G::N))
                break;
            if (occ.test(G::bitOf(static_cast<std::size_t>(rr),
                                  static_cast<std::size_t>(ff)))) {
                found = true;
                break;
            }
        }
        if (!found)
            continue; // no hurdle in this direction
        const int lr = rr + d[0], lf = ff + d[1];
        if (lr < 0 || lr >= static_cast<int>(G::M) || lf < 0 ||
            lf >= static_cast<int>(G::N))
            continue; // hurdle on the rim -- nowhere to land
        out.toggle(G::bitOf(static_cast<std::size_t>(lr),
                            static_cast<std::size_t>(lf)));
    }
    return out;
}

// Brute-force dragon: bishop slides plus a Xiangqi horse leap, so it is blocked
// two ways -- by ray blockers and by hobbled legs.
template <class BB>
BB paradigmDragonRef(std::size_t r, std::size_t f, const BB &occ) {
    return bishopRef<BB>(r, f, occ) | xiangqiHorseRef<BB>(r, f, occ);
}

// P's moves as written, walked square by square: each capturing step whose leg
// is empty, each ray to its first blocker.
template <Piece P, class BB>
BB walkRef(Color c, std::size_t r, std::size_t f, const BB &occ) {
    using G = Geo<BB>;
    const auto on = [](int rr, int ff) {
        return rr >= 0 && rr < static_cast<int>(G::M) && ff >= 0 &&
               ff < static_cast<int>(G::N);
    };
    const auto at = [](int rr, int ff) {
        return G::bitOf(static_cast<std::size_t>(rr),
                        static_cast<std::size_t>(ff));
    };
    const int ahead = c == White ? -1 : 1;
    const int r0 = static_cast<int>(r), f0 = static_cast<int>(f);
    BB out;
    for (const A::Step st : A::Movement<P>::steps) {
        const int tr = r0 + ahead * st.ahead, tf = f0 + st.aside;
        const int lr = r0 + ahead * st.legAhead, lf = f0 + st.legAside;
        const bool legged = st.legAhead || st.legAside;
        if ((st.mode & A::Capture) && on(tr, tf) &&
            (!legged || (on(lr, lf) && !occ.test(at(lr, lf)))))
            out |= BB::squareToBitboard(at(tr, tf));
    }
    for (const A::Ray ray : A::Movement<P>::rays)
        for (int rr = r0 + ahead * ray.ahead, ff = f0 + ray.aside; on(rr, ff);
             rr += ahead * ray.ahead, ff += ray.aside) {
            out |= BB::squareToBitboard(at(rr, ff));
            if (occ.test(at(rr, ff)))
                break;
        }
    return out;
}

inline constexpr auto AllPieces = [] {
    std::array<Piece, static_cast<std::size_t>(Piece::None)> all{};
    for (std::size_t i = 0; i < all.size(); ++i)
        all[i] = static_cast<Piece>(i);
    return all;
}();

TYPED_TEST(AttacksTest, Bishop) {
    expectPiece<Piece::Bishop, TypeParam>(bishopRef<TypeParam>);
}

TYPED_TEST(AttacksTest, Rook) {
    expectPiece<Piece::Rook, TypeParam>(rookRef<TypeParam>);
}

TYPED_TEST(AttacksTest, XiangqiHorse) {
    expectPiece<Piece::XiangqiHorse, TypeParam>(xiangqiHorseRef<TypeParam>);
}

TYPED_TEST(AttacksTest, Grasshopper) {
    expectPiece<Piece::Grasshopper, TypeParam>(grasshopperRef<TypeParam>);
}

TYPED_TEST(AttacksTest, ParadigmDragon) {
    expectPiece<Piece::ParadigmDragon, TypeParam>(paradigmDragonRef<TypeParam>);
}

// Every piece that doesn't hop, read from its moves as data.
TYPED_TEST(AttacksTest, EveryPieceMatchesItsMoves) {
    Tilted::Util::staticFor<AllPieces.size()>([]<std::size_t I>() {
        constexpr Piece P = AllPieces[I];
        SCOPED_TRACE(Tilted::PieceNames[I]);
        if constexpr (!A::Movement<P>::hops)
            expectMatches<TypeParam>(
                [](Color c, Square s, const TypeParam &o) {
                    return A::PieceAttacks<P>(c, s, o);
                },
                walkRef<P, TypeParam>);
    });
}

// With every type on the board at once, a square's attackers are exactly the
// pieces whose attacks reach it, over dense to sparse boards.
TYPED_TEST(AttacksTest, AttackersReverseAttacks) {
    using BB = TypeParam;
    using G = Geo<BB>;
    constexpr std::size_t types = AllPieces.size();
    Random rng{0xD1B54A32D192ED03ULL};
    BB occ = ~BB{};
    for (int round = 0; round < 4; ++round) {
        occ &= randomOccupancy<BB>(rng);
        std::array<BB, types> boards{};
        std::array<BB, 2> sides{};
        for (BB b = occ; !b.empty();) {
            const BB one = BB::squareToBitboard(b.popLeastSquare());
            boards[rng() % types] |= one;
            sides[rng() & 1] |= one;
        }
        std::array<std::array<BB, G::bitSpan>, 2> expected{};
        Tilted::Util::staticFor<types>([&]<std::size_t I>() {
            for (const Color c : {Black, White})
                for (BB b = boards[I] & sides[c]; !b.empty();) {
                    const Square t = b.popLeastSquare();
                    for (BB to = A::PieceAttacks<AllPieces[I]>(c, t, occ);
                         !to.empty();)
                        expected[c][to.popLeastSquare()] |=
                            BB::squareToBitboard(t);
                }
        });
        for (const Color c : {Black, White})
            for (std::size_t r = 0; r < G::M; ++r)
                for (std::size_t f = 0; f < G::N; ++f) {
                    const Square s = G::bitOf(r, f);
                    const auto lines = A::LinesThrough<AllPieces>(s, occ);
                    BB from{};
                    Tilted::Util::staticFor<types>([&]<std::size_t I>() {
                        from |= A::PieceAttackers<AllPieces[I]>(
                            c, s, occ, lines, boards[I] & sides[c]);
                    });
                    EXPECT_EQ(from, expected[c][s])
                        << "round=" << round << " c=" << c << " r=" << r
                        << " f=" << f;
                }
    }
}

// Pieces face the enemy: a pawn takes only ahead, a lance slides only ahead,
// and a shogi knight leaps only ahead.
TEST(Attacks, PiecesFaceTheEnemy) {
    using BB = Bitboard<8, 8>;
    const auto squares = [](std::initializer_list<std::string_view> names) {
        BB b;
        for (const std::string_view name : names)
            b |= BB::squareToBitboard(BB::algebraicToSquare(name));
        return b;
    };
    const Square e4 = BB::algebraicToSquare("e4");
    const BB occ = squares({"e4", "e7"});
    EXPECT_EQ(A::PieceAttacks<Piece::Pawn>(White, e4, occ),
              squares({"d5", "f5"}));
    EXPECT_EQ(A::PieceAttacks<Piece::Pawn>(Black, e4, occ),
              squares({"d3", "f3"}));
    EXPECT_EQ(A::PieceAttacks<Piece::Lance>(White, e4, occ),
              squares({"e5", "e6", "e7"}));
    EXPECT_EQ(A::PieceAttacks<Piece::Lance>(Black, e4, occ),
              squares({"e3", "e2", "e1"}));
    EXPECT_EQ(A::PieceAttacks<Piece::ShogiKnight>(White, e4, occ),
              squares({"d6", "f6"}));
    EXPECT_EQ(A::PieceAttacks<Piece::ShogiKnight>(Black, e4, occ),
              squares({"d2", "f2"}));
}
