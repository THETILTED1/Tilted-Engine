export module Consts;

import std;

export namespace Tilted {

using Square = std::size_t;
enum Color { Black, White };

using Score = int;
using Depth = int;

using Hash = std::uint64_t;

inline constexpr Score VICTORY = 20000;
inline constexpr Score DRAW = 0;

inline constexpr Depth MAX_PLY = 128;

inline constexpr std::size_t MAX_THREADS = 8;

// Most of one kind a pocket can hold: all 16 pawns.
inline constexpr std::size_t MAX_IN_HAND = 16;

inline constexpr std::size_t MAX_HISTORY_LEN = 256;

enum class Piece {
    Pawn,
    Knight,
    King,
    Bishop,
    Rook,
    Queen,
    ShogiPawn,
    StoneGeneral,
    SidePawn,
    Alfil,
    Dabbaba,
    Ferz,
    Wazir,
    Lance,
    ShogiKnight,
    Silver,
    Gold,
    XiangqiHorse,
    Camel,
    Grasshopper,
    Wildebeest,
    General,
    Horse,
    Dragon,
    ParadigmDragon,
    Archbishop,
    Chancellor,
    Amazon,
    None,
};

// chess.com's capture scores and shogi's impasse counts, not search weights,
// hence the bishop's 5; the king's is a commoner's.
inline constexpr std::array<int, static_cast<std::size_t>(Piece::None)>
    PieceValues{1, 3, 3, 5, 5, 9, 1, 1, 1, 1, 1, 1, 1, 1,
                1, 1, 1, 2, 3, 3, 5, 5, 5, 5, 7, 7, 7, 12};

inline constexpr std::array<std::string_view,
                            static_cast<std::size_t>(Piece::None)>
    PieceNames{"Pawn",           "Knight",       "King",        "Bishop",
               "Rook",           "Queen",        "ShogiPawn",   "StoneGeneral",
               "SidePawn",       "Alfil",        "Dabbaba",     "Ferz",
               "Wazir",          "Lance",        "ShogiKnight", "Silver",
               "Gold",           "XiangqiHorse", "Camel",       "Grasshopper",
               "Wildebeest",     "General",      "Horse",       "Dragon",
               "ParadigmDragon", "Archbishop",   "Chancellor",  "Amazon"};

enum class Variant {
    Chess,
    Atomic,
    Antichess,
    ThreeCheck, // KvK insufficient
    Horde,      // pawns with no moves = stalemate, no pawns = checkmate
    KingOfTheHill,
    RacingKings, // taboo, no checks
    Chaturanga,
    Paradigm,
    MiniForest, // points are shared, pawns promote to F as well, 20 for mate,
    XXL, // pawns auto-queen on 8th rank, double push but no enpassant, 3rd from
         // left, 2nd from right castle
    Gothic,
    BehindTheMirror,
    Setup, // 39 points, no return to pocket, checks force blocks in setup
    Tinyhouse,
    Crazyhouse, // can place pieces in stalemate
    Seirawan,   // can only place when first piece move
    Petrified,  // sideways pawns, +20 for mate, "the points are shared", pawns
                // aren't affected by petrified?, king can't take, promoted full
                // value
    Spell,      // unsupported
    Jungle, // pawns promote to EHV, 20 pts for mate, "the points are shared"
    Duck,
    Clobber,
    Cloister, // 6x6 minus center 2x2, Wazirs only, no royal, petrified,
              // stalemate loses, droppable captures
    Trapdoor,
    None
};

constexpr std::size_t VARIANTS = static_cast<std::size_t>(Variant::None);

} // namespace Tilted
