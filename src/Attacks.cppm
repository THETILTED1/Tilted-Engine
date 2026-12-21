export module Attacks;

import std;
export import Variants;
import Util;

export namespace Tilted::Attacks {

enum Mode { Move = 1, Capture = 2, Both = Move | Capture };

// As White sees it: `ahead` toward Black, `aside` toward the last file; Black's
// mirror it. A nonzero leg is a square, measured alike, that must be empty.
struct Step {
    int ahead, aside;
    Mode mode = Both;
    int legAhead = 0, legAside = 0;
    constexpr auto operator<=>(const Step &) const = default;
};

struct Ray {
    int ahead, aside;
    constexpr auto operator<=>(const Ray &) const = default;
};

// The leap (a, b) in every reflection: four steps when a is 0 or equals b,
// eight otherwise.
template <int A, int B>
inline constexpr auto Leaper = [] {
    std::array<Step, A == 0 || A == B ? 4 : 8> steps{};
    std::size_t k = 0;
    const auto add = [&](const Step s) {
        if (std::ranges::find(steps.begin(), steps.begin() + k, s) ==
            steps.begin() + k)
            steps[k++] = s;
    };
    for (const int sa : {1, -1})
        for (const int sb : {1, -1}) {
            add({sa * A, sb * B});
            add({sa * B, sb * A});
        }
    return steps;
}();

inline constexpr std::array<Ray, 4> Orthogonal{
    {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
inline constexpr std::array<Ray, 4> Diagonal{
    {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};

// A piece's moves as data: the leaps it makes, the directions it slides, and
// whether it hops instead (the grasshopper, which keeps its own function).
struct Mover {
    static constexpr std::array<Step, 0> steps{};
    static constexpr std::array<Ray, 0> rays{};
    static constexpr bool hops = false;
};

template <Piece> struct Movement;

template <> struct Movement<Piece::Pawn> : Mover {
    static constexpr auto steps = std::to_array<Step>(
        {{1, 0, Mode::Move}, {1, -1, Mode::Capture}, {1, 1, Mode::Capture}});
};
template <> struct Movement<Piece::Knight> : Mover {
    static constexpr auto steps = Leaper<1, 2>;
};
template <> struct Movement<Piece::King> : Mover {
    static constexpr auto steps = Util::join(Leaper<0, 1>, Leaper<1, 1>);
};
template <> struct Movement<Piece::Bishop> : Mover {
    static constexpr auto rays = Diagonal;
};
template <> struct Movement<Piece::Rook> : Mover {
    static constexpr auto rays = Orthogonal;
};
template <> struct Movement<Piece::Queen> : Mover {
    static constexpr auto rays = Util::join(Orthogonal, Diagonal);
};
template <> struct Movement<Piece::ShogiPawn> : Mover {
    static constexpr auto steps = std::to_array<Step>({{1, 0}});
};
template <> struct Movement<Piece::StoneGeneral> : Mover {
    static constexpr auto steps = std::to_array<Step>({{1, -1}, {1, 1}});
};
template <> struct Movement<Piece::SidePawn> : Mover {
    static constexpr auto steps = std::to_array<Step>({{1, 0, Mode::Move},
                                                       {0, -1, Mode::Move},
                                                       {0, 1, Mode::Move},
                                                       {1, -1, Mode::Capture},
                                                       {1, 1, Mode::Capture}});
};
template <> struct Movement<Piece::Alfil> : Mover {
    static constexpr auto steps = Leaper<2, 2>;
};
template <> struct Movement<Piece::Dabbaba> : Mover {
    static constexpr auto steps = Leaper<0, 2>;
};
template <> struct Movement<Piece::Ferz> : Mover {
    static constexpr auto steps = Leaper<1, 1>;
};
template <> struct Movement<Piece::Wazir> : Mover {
    static constexpr auto steps = Leaper<0, 1>;
};
template <> struct Movement<Piece::Lance> : Mover {
    static constexpr auto rays = std::to_array<Ray>({{1, 0}});
};
template <> struct Movement<Piece::ShogiKnight> : Mover {
    static constexpr auto steps = std::to_array<Step>({{2, -1}, {2, 1}});
};
template <> struct Movement<Piece::Silver> : Mover {
    static constexpr auto steps =
        Util::join(Leaper<1, 1>, std::to_array<Step>({{1, 0}}));
};
template <> struct Movement<Piece::Gold> : Mover {
    static constexpr auto steps =
        Util::join(Leaper<0, 1>, std::to_array<Step>({{1, -1}, {1, 1}}));
};
// The xiangqi horse: a knight's leap past the orthogonal square next to it.
template <> struct Movement<Piece::XiangqiHorse> : Mover {
    static constexpr auto steps = [] {
        auto steps = Leaper<1, 2>;
        for (Step &s : steps) {
            s.legAhead = s.ahead / 2;
            s.legAside = s.aside / 2;
        }
        return steps;
    }();
};
template <> struct Movement<Piece::Camel> : Mover {
    static constexpr auto steps = Leaper<1, 3>;
};
template <> struct Movement<Piece::Grasshopper> : Mover {
    static constexpr bool hops = true;
};
template <> struct Movement<Piece::Wildebeest> : Mover {
    static constexpr auto steps = Util::join(Leaper<1, 2>, Leaper<1, 3>);
};
template <> struct Movement<Piece::General> : Mover {
    static constexpr auto steps =
        Util::join(Leaper<0, 1>, Leaper<1, 1>, Leaper<1, 2>);
};
template <> struct Movement<Piece::Horse> : Mover {
    static constexpr auto steps = Leaper<0, 1>;
    static constexpr auto rays = Diagonal;
};
template <> struct Movement<Piece::Dragon> : Mover {
    static constexpr auto steps = Leaper<1, 1>;
    static constexpr auto rays = Orthogonal;
};
template <> struct Movement<Piece::ParadigmDragon> : Mover {
    static constexpr auto steps = Movement<Piece::XiangqiHorse>::steps;
    static constexpr auto rays = Diagonal;
};
template <> struct Movement<Piece::Archbishop> : Mover {
    static constexpr auto steps = Leaper<1, 2>;
    static constexpr auto rays = Diagonal;
};
template <> struct Movement<Piece::Chancellor> : Mover {
    static constexpr auto steps = Leaper<1, 2>;
    static constexpr auto rays = Orthogonal;
};
template <> struct Movement<Piece::Amazon> : Mover {
    static constexpr auto steps = Leaper<1, 2>;
    static constexpr auto rays = Util::join(Orthogonal, Diagonal);
};

// Whether any piece needs an empty leg or a hurdle.
template <auto Pieces>
inline constexpr bool Hobbled = [] {
    bool hobbled = false;
    Util::staticFor<Pieces.size()>([&]<std::size_t I>() {
        using D = Movement<Pieces[I]>;
        hobbled |= D::hops || std::ranges::any_of(D::steps, [](Step s) {
                       return s.legAhead || s.legAside;
                   });
    });
    return hobbled;
}();

// The squares a P of side c on s attacks: those it could capture on, so a
// pawn's quiet step is not among them.
template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PieceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occ);

// The lines through s that any of Pieces slides along, so a set of attacker
// lookups slides each line once.
template <auto Pieces, std::size_t M, std::size_t N>
constexpr std::array<Bitboard<M, N>, 4> LinesThrough(Square s,
                                                     const Bitboard<M, N> &occ);

// Of side c's Ps on `from`, those that attack s. `lines` must come from
// LinesThrough for a set that includes P.
template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N>
PieceAttackers(Color c, Square s, const Bitboard<M, N> &occ,
               const std::array<Bitboard<M, N>, 4> &lines,
               const Bitboard<M, N> &from);

// The grasshopper: along any queen line, the square just past the first piece.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> GrasshopperAttacks(Square s,
                                            const Bitboard<M, N> &occ);

} // namespace Tilted::Attacks

// Table definitions, #included into the purview for constexpr reachability.
#include "Attacks.inl"
