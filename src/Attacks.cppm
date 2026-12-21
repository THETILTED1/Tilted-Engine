export module Attacks;

import std;
export import Variants;

export namespace Tilted::Attacks {

// Simple leapers: occupancy-independent -- the piece reaches every square its
// move vector hits (all sign/axis reflections), ignoring what's between.

// Wazir (0,1): one step orthogonally.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> WazirAttacks(Square s);

// Ferz (1,1): one step diagonally.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> FerzAttacks(Square s);

// Dabbaba (0,2): a two-square orthogonal jump.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> DabbabaAttacks(Square s);

// Alfil (2,2): a two-square diagonal jump.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> AlfilAttacks(Square s);

// Knight (1,2): the standard leaper.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> KnightAttacks(Square s);

// Camel (1,3): the long knight of Tamerlane chess.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> CamelAttacks(Square s);

// Forward leapers take a side: White's forward is north, toward rank 0.

// Pawn captures: the two forward diagonals.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PawnAttacks(Color c, Square s);

// Shogi pawn: one step forward.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> ShogiPawnAttacks(Color c, Square s);

// Shogi knight: two forward and one aside.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> ShogiKnightAttacks(Color c, Square s);

// Occupancy-dependent pieces: the reachable set depends on the current board,
// so each takes the full occupancy alongside the source square.

// Xiangqi horse: moves as a (1,2) leaper but is blocked ("hobbled") by a piece
// on the orthogonally adjacent square along its leg.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> XiangqiHorseAttacks(Square s,
                                             const Bitboard<M, N> &occupancy);

// Bishop: slides diagonally until it hits (and includes) the first blocker.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> BishopAttacks(Square s,
                                       const Bitboard<M, N> &occupancy);

// Rook: slides orthogonally until it hits (and includes) the first blocker.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> RookAttacks(Square s, const Bitboard<M, N> &occupancy);

// Lance: slides forward along its file until it hits the first blocker.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> LanceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occupancy);

// Grasshopper: travels along queen lines but must hop over exactly one piece,
// the hurdle, landing on the square immediately beyond it.
template <std::size_t M, std::size_t N>
constexpr Bitboard<M, N> GrasshopperAttacks(Square s,
                                            const Bitboard<M, N> &occupancy);

// Unified dispatch. The piece is a template parameter, so the switch below
// collapses to a single case per instantiation -- no runtime branch. Only the
// forward pieces read the side.
template <Piece P, std::size_t M, std::size_t N>
constexpr Bitboard<M, N> PieceAttacks(Color c, Square s,
                                      const Bitboard<M, N> &occ);

// Each list is headed by a primitive shape, then every piece whose attacks
// include it -- so one generation per list covers all of them.
inline constexpr std::array RookLike{Piece::Rook, Piece::Queen, Piece::Dragon,
                                     Piece::Chancellor, Piece::Amazon};
inline constexpr std::array BishopLike{Piece::Bishop,     Piece::Queen,
                                       Piece::Horse,      Piece::ParadigmDragon,
                                       Piece::Archbishop, Piece::Amazon};
inline constexpr std::array KnightLike{Piece::Knight,     Piece::Wildebeest,
                                       Piece::General,    Piece::Archbishop,
                                       Piece::Chancellor, Piece::Amazon};
inline constexpr std::array WazirLike{Piece::Wazir, Piece::King, Piece::Gold,
                                      Piece::General, Piece::Horse};
inline constexpr std::array FerzLike{Piece::Ferz, Piece::King, Piece::Silver,
                                     Piece::General, Piece::Dragon};
inline constexpr std::array CamelLike{Piece::Camel, Piece::Wildebeest};
inline constexpr std::array AlfilLike{Piece::Alfil};
inline constexpr std::array DabbabaLike{Piece::Dabbaba};
inline constexpr std::array PawnLike{Piece::Pawn, Piece::StoneGeneral,
                                     Piece::SidePawn, Piece::Gold};
inline constexpr std::array ShogiPawnLike{Piece::ShogiPawn, Piece::Silver};
inline constexpr std::array ShogiKnightLike{Piece::ShogiKnight};
inline constexpr std::array LanceLike{Piece::Lance};

// Kept out of Shapes: a horse's hobbled leg or a grasshopper's hurdle sits
// beside the mover, so neither reverses.
inline constexpr std::array XiangqiHorseLike{Piece::XiangqiHorse,
                                             Piece::ParadigmDragon};
inline constexpr std::array GrasshopperLike{Piece::Grasshopper};

inline constexpr std::tuple Shapes{RookLike,      BishopLike,      KnightLike,
                                   WazirLike,     FerzLike,        CamelLike,
                                   AlfilLike,     DabbabaLike,     PawnLike,
                                   ShogiPawnLike, ShogiKnightLike, LanceLike};

} // namespace Tilted::Attacks

// Table definitions, #included into the purview for constexpr reachability.
#include "Attacks.inl"