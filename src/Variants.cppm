export module Variants;

import std;
export import Consts;
export import Bitboard;

namespace Tilted {

// Unqualified enumerators for the declarations below. Deliberately outside the
// export block: importers keep needing Piece::.
using enum Piece;

} // namespace Tilted

export namespace Tilted {

struct Shape {
    std::size_t ranks, cols;
};

struct Castle {
    std::string_view rook, king;
};

// -1 when the list lacks the piece, which is how a variant with no royal ends
// up with Royal = -1.
constexpr int IndexOf(std::span<const Piece> ps, Piece p) {
    for (std::size_t i = 0; i < ps.size(); ++i)
        if (ps[i] == p)
            return static_cast<int>(i);
    return -1;
}

// Pieces minus every piece in Out, in order. Piece::None in Out removes
// nothing, which is how a variant with no royal keeps its king.
template <auto Pieces, auto Out> consteval auto Without() {
    constexpr std::size_t n = [] {
        std::size_t k = 0;
        for (Piece p : Pieces)
            if (IndexOf(Out, p) < 0)
                ++k;
        return k;
    }();

    std::array<Piece, n> result{};
    std::size_t i = 0;
    for (Piece p : Pieces)
        if (IndexOf(Out, p) < 0)
            result[i++] = p;
    return result;
}

// Literals more than one variant happens to want. Shared values, not shared
// rules: a variant still states that it uses them.
inline constexpr auto ChessMen =
    std::to_array({Pawn, Knight, King, Bishop, Rook, Queen});
inline constexpr auto CapablancaMen = std::to_array(
    {Pawn, Knight, King, Bishop, Rook, Queen, Archbishop, Chancellor});
inline constexpr std::string_view StandardFen =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Every field at its default. A variant derives from this alone, never from
// another variant, so none inherits another's rules.
struct Defaults {
    static constexpr auto pieces = ChessMen;
    // One per slot, spelled as CuteChess or Fairy-Stockfish spell the variant.
    static constexpr std::string_view Letters = "PNKBRQ";
    static constexpr Piece RoyalPiece = King;
    // Belongs to no side: blocks, and either side may take it for its value,
    // but it never moves or attacks. None disables.
    static constexpr Piece Neutral = None;
    // Empty means every piece but the pawn and the royal, or none without a
    // pawn.
    static constexpr std::array<Piece, 0> Promotions{};
    // Counted from the side's own first rank; 0 means the last rank.
    static constexpr std::size_t PromotionRank = 0;
    static constexpr std::array<Piece, 0> Drops{};
    // Never read while empty, so 8x8 suits every board; a variant with a hill
    // or walls declares its own as Bits<V>.
    static constexpr Bitboard<8, 8> Hill{};
    static constexpr Bitboard<8, 8> Walls{};

    static constexpr std::string_view Name = "";
    static constexpr std::string_view StartFen = ""; // supported variants only

    static constexpr Shape Dims{8, 8};

    // The side left with no legal move: -1 loses, 0 draws, 1 wins.
    static constexpr int Stalemate = 0;

    static constexpr int Checky = 0; // checks that win; 0 disables

    // Insufficient-material draw: 0 none, 1 also draws a lone minor, 2 draws
    // only two bare royals, so a bared king loses and a check still wins.
    static constexpr int Insufficient = 0;

    // Scored for the win; a lead above it lets a side claim. 0 disables.
    static constexpr int VictoryPoints = 0;

    // Points each side spends placing its army before the first move. 0
    // disables.
    static constexpr int SetupBudget = 0;

    // After Black's move this many, the outer ring turns to wall and whatever
    // stands on it falls, kings included. 0 disables.
    static constexpr int Doors = 0;

    static constexpr bool Regicide = false;
    static constexpr bool Compulsory = false;
    static constexpr bool Petrified = false;
    // Squares blocked for good once made, as stones are; the duck moves every
    // turn, so it is not one.
    static constexpr bool Bricks = false;
    static constexpr bool Duck = false;
    static constexpr bool Spells = false;
    // Drops enter only by gating, onto the square a back-rank piece leaves.
    static constexpr bool Gating = false;

    // Counted from the side's own first rank.
    static constexpr std::array<std::size_t, 1> DoublePush{2};
    static constexpr bool Castling = true;
    // Per castling letter, K Q k q: the rook's home and the king's landing.
    // Empty means chess's squares, counted from the board's edges.
    static constexpr std::array<Castle, 0> CastleSquares{};

    static constexpr bool Supported = false;
};

// One specialization per variant, and every Variant needs one: Zobrist sizes
// its tables over the whole enum.
// Supported: Chess, Antichess, Horde, KingOfTheHill, Chaturanga, Paradigm, XXL,
// Gothic.
template <Variant V> struct Rules;

template <Variant V>
using Bits = Bitboard<Rules<V>::Dims.ranks, Rules<V>::Dims.cols>;

// Adds what follows from a variant's rules. Defaults can't work these out: a
// variant overrides its fields after Defaults is defined.
template <Variant V> struct Ruleset : Rules<V> {
    static_assert(std::ranges::is_sorted(Rules<V>::pieces),
                  "pieces follow the Piece enum's order");

    static constexpr std::size_t Types = Rules<V>::pieces.size();
    static constexpr int Royal =
        IndexOf(Rules<V>::pieces, Rules<V>::RoyalPiece);
    static constexpr auto Promotions = [] {
        if constexpr (!Rules<V>::Promotions.empty())
            return Rules<V>::Promotions;
        else if constexpr (IndexOf(Rules<V>::pieces, Pawn) < 0)
            return std::array<Piece, 0>{};
        else
            return Without<Rules<V>::pieces,
                           std::array{Pawn, Rules<V>::RoyalPiece}>();
    }();

    static constexpr bool EnPassant =
        IndexOf(Rules<V>::pieces, Pawn) >= 0 && !Rules<V>::DoublePush.empty();

    static constexpr std::array<Bits<V>, 2> DoublePushFrom = [] {
        std::array<Bits<V>, 2> masks{};
        for (const std::size_t rank : Rules<V>::DoublePush)
            masks[White] |= Bits<V>::rankMask((Bits<V>::ranks() - rank) *
                                              Bits<V>::innerCols());
        masks[Black] = masks[White].rankMirror();
        return masks;
    }();
};

template <> struct Rules<Variant::Chess> : Defaults {
    static constexpr std::string_view Name = "chess";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Insufficient = 1;
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::Atomic> : Defaults {
    static constexpr std::string_view Name = "atomic";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Insufficient = 2;
};

// No royal, so the king is promotable like any other man.
template <> struct Rules<Variant::Antichess> : Defaults {
    static constexpr Piece RoyalPiece = Piece::None;
    static constexpr std::string_view Name = "antichess";
    static constexpr std::string_view StartFen =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 0 1";
    static constexpr int Stalemate = 1;
    static constexpr bool Compulsory = true;
    static constexpr bool Castling = false;
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::ThreeCheck> : Defaults {
    static constexpr std::string_view Name = "3check";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Checky = 3;
};

// White is a kingless pawn swarm, so only Black holds castling rights.
template <> struct Rules<Variant::Horde> : Defaults {
    static constexpr std::string_view Name = "horde";
    static constexpr std::string_view StartFen =
        "rnbqkbnr/pppppppp/8/1PP2PP1/PPPPPPPP/PPPPPPPP/PPPPPPPP/PPPPPPPP w kq "
        "- 0 1";
    static constexpr auto DoublePush = std::to_array<std::size_t>({1, 2});
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::KingOfTheHill> : Defaults {
    static constexpr std::string_view Name = "kingofthehill";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr auto Hill =
        Bits<Variant::KingOfTheHill>::fromAlgebraic({"d4", "e4", "d5", "e5"});
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::RacingKings> : Defaults {
    static constexpr auto pieces =
        std::to_array({Knight, King, Bishop, Rook, Queen});
    static constexpr std::string_view Letters = "NKBRQ";
    static constexpr std::string_view Name = "racingkings";
    static constexpr auto Hill = Bits<Variant::RacingKings>::rankMask(0);
    static constexpr bool Castling = false;
};

// Fairy-Stockfish's shatranj, start included: its own chaturanga puts the king
// on e1.
template <> struct Rules<Variant::Chaturanga> : Defaults {
    static constexpr auto pieces =
        std::to_array({Pawn, Knight, King, Rook, Alfil, Ferz});
    static constexpr std::string_view Letters = "PNKRBQ";
    static constexpr std::string_view Name = "chaturanga";
    static constexpr std::string_view StartFen =
        "rnbkqbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBKQBNR w - - 0 1";
    static constexpr auto Promotions = std::to_array({Ferz});
    static constexpr int Stalemate = -1;
    static constexpr int Insufficient = 2;
    static constexpr std::array<std::size_t, 0> DoublePush{};
    static constexpr bool Castling = false;
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::Paradigm> : Defaults {
    static constexpr auto pieces =
        std::to_array({Pawn, Knight, King, Rook, Queen, ParadigmDragon});
    static constexpr std::string_view Letters = "PNKRQB";
    static constexpr std::string_view Name = "paradigm";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Insufficient = 1;
    static constexpr bool Supported = true;
};

// The ferz is promotion-only: none stands in the start position, but the list
// must field one for a pawn to have something to become.
template <> struct Rules<Variant::MiniForest> : Defaults {
    static constexpr auto pieces = std::to_array(
        {Pawn, King, Bishop, Alfil, Dabbaba, Ferz, Camel, Grasshopper});
    static constexpr std::string_view Letters = "PKBISFCG";
    static constexpr std::string_view Name = "miniforest";
    static constexpr auto Walls =
        Bits<Variant::MiniForest>::fromDiagram("X.X.X.X."
                                               ".X.X.X.X"
                                               "X.X.X.X."
                                               ".X.X.X.X"
                                               "X.X.X.X."
                                               ".X.X.X.X"
                                               "X.X.X.X."
                                               ".X.X.X.X");
    static constexpr bool Regicide = true;
    static constexpr int VictoryPoints = 20;
    static constexpr std::array<std::size_t, 0> DoublePush{};
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::XXL> : Defaults {
    static constexpr auto pieces =
        std::to_array({Pawn, Knight, King, Bishop, Rook, Queen, Camel, General,
                       Archbishop, Chancellor, Amazon});
    static constexpr std::string_view Letters = "PNKBRQCMHEA";
    static constexpr std::string_view Name = "xxl";
    static constexpr std::string_view StartFen =
        "rnbhcmakmcebnr/pppppppppppppp/14/14/14/14/14/14/14/14/14/14/"
        "PPPPPPPPPPPPPP/RNBHCMAKMCEBNR w KQkq - 0 1";
    static constexpr auto Promotions = std::to_array({Queen});
    static constexpr std::size_t PromotionRank = 8;
    static constexpr Shape Dims{14, 14};
    static constexpr bool Supported = true;
};

template <> struct Rules<Variant::Gothic> : Defaults {
    static constexpr auto pieces = CapablancaMen;
    static constexpr std::string_view Letters = "PNKBRQAC";
    static constexpr std::string_view Name = "gothic";
    static constexpr std::string_view StartFen =
        "rnbqckabnr/pppppppppp/10/10/10/10/PPPPPPPPPP/RNBQCKABNR w KQkq - 0 1";
    static constexpr Shape Dims{8, 10};
    static constexpr bool Supported = true;
};

// Two King slots: IndexOf finds the first, so Royal lands on it and the second
// is an ordinary capturable king.
template <> struct Rules<Variant::BehindTheMirror> : Defaults {
    static constexpr auto pieces =
        std::to_array({Pawn, Knight, King, King, Bishop, Rook, Queen});
    static constexpr std::string_view Letters = "PNKMBRQ";
    static constexpr std::string_view Name = "behindthemirror";
    static constexpr std::size_t PromotionRank = 11;
    static constexpr std::array<std::size_t, 1> DoublePush{5};
    static constexpr Shape Dims{14, 14};
    static constexpr int Checky = 5;
    static constexpr auto Walls =
        Bits<Variant::BehindTheMirror>::fromDiagram("XXXX.XXXX.XXXX"
                                                    "XXX.XX..XX.XXX"
                                                    "XXXXX....XXXXX"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "......XX......"
                                                    "XXXXX....XXXXX"
                                                    "XXX.XX..XX.XXX"
                                                    "XXXX.XXXX.XXXX");
    // Black's letters are mirrored: k castles toward a11.
    static constexpr std::array<Castle, 4> CastleSquares{
        {{"n4", "m4"}, {"i4", "j4"}, {"a11", "b11"}, {"f11", "e11"}}};
};

// Unconfirmed whether the king is placed from the pocket too.
template <> struct Rules<Variant::Setup> : Defaults {
    static constexpr std::string_view Name = "setup";
    static constexpr auto Drops = pieces;
    static constexpr int Insufficient = 1;
    static constexpr int SetupBudget = 39;
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::Tinyhouse> : Defaults {
    static constexpr auto pieces =
        std::to_array({Pawn, King, Ferz, Wazir, XiangqiHorse});
    static constexpr std::string_view Letters = "PKFWU";
    static constexpr std::string_view Name = "tinyhouse";
    static constexpr Shape Dims{4, 4};
    static constexpr int Stalemate = 1;
    static constexpr auto Drops = Without<pieces, std::array{King}>();
    static constexpr std::array<std::size_t, 0> DoublePush{};
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::Crazyhouse> : Defaults {
    static constexpr std::string_view Name = "crazyhouse";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr auto Drops = Without<pieces, std::array{King}>();
};

// Hawk and elephant wait in hand to be gated in, never dropped freely.
template <> struct Rules<Variant::Seirawan> : Defaults {
    static constexpr auto pieces = CapablancaMen;
    static constexpr std::string_view Letters = "PNKBRQHE";
    static constexpr std::string_view Name = "seirawan";
    static constexpr auto Drops = std::to_array({Archbishop, Chancellor});
    static constexpr bool Gating = true;
};

template <> struct Rules<Variant::Petrified> : Defaults {
    static constexpr std::string_view Name = "petrified";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr bool Petrified = true;
    static constexpr bool Bricks = true;
    static constexpr int VictoryPoints = 20;
};

template <> struct Rules<Variant::Spell> : Defaults {
    static constexpr std::string_view Name = "spell";
    static constexpr bool Spells = true;
};

// The grasshopper is royal here, so the variant fields no king at all.
template <> struct Rules<Variant::Jungle> : Defaults {
    static constexpr auto pieces = std::to_array(
        {Pawn, Knight, Camel, Grasshopper, Wildebeest, Archbishop, Chancellor});
    static constexpr std::string_view Letters = "PNCGVHE";
    static constexpr Piece RoyalPiece = Grasshopper;
    static constexpr Piece Neutral = Amazon;
    static constexpr std::string_view Name = "jungle";
    static constexpr auto Promotions =
        std::to_array({Wildebeest, Archbishop, Chancellor});
    static constexpr Shape Dims{8, 10};
    static constexpr int VictoryPoints = 20;
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::Duck> : Defaults {
    static constexpr std::string_view Name = "duck";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Stalemate = 1;
    static constexpr bool Regicide = true;
    static constexpr bool Duck = true;
};

template <> struct Rules<Variant::Clobber> : Defaults {
    static constexpr auto pieces = std::to_array({Pawn, King, Rook, Wazir});
    static constexpr std::string_view Letters = "PKRW";
    static constexpr std::string_view Name = "clobber";
    static constexpr Shape Dims{6, 8};
    static constexpr auto Walls =
        Bits<Variant::Clobber>::fromDiagram(".....X.X"
                                            ".....X.X"
                                            ".....XX."
                                            ".....XX."
                                            ".....X.X"
                                            ".....X.X");
    static constexpr auto Hill =
        Bits<Variant::Clobber>::fromAlgebraic({"g2", "g5"});
    static constexpr int Stalemate = 1;
    static constexpr bool Compulsory = true;
    static constexpr std::array<std::size_t, 0> DoublePush{};
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::Cloister> : Defaults {
    static constexpr auto pieces = std::to_array({Wazir});
    static constexpr std::string_view Letters = "W";
    static constexpr Piece RoyalPiece = Piece::None;
    static constexpr std::string_view Name = "cloister";
    static constexpr auto Drops = pieces;
    static constexpr Shape Dims{6, 6};
    static constexpr int Stalemate = -1;
    static constexpr auto Walls =
        Bits<Variant::Cloister>::fromDiagram("......"
                                             "......"
                                             "..XX.."
                                             "..XX.."
                                             "......"
                                             "......");
    static constexpr bool Petrified = true;
    static constexpr bool Bricks = true;
    static constexpr bool Castling = false;
};

template <> struct Rules<Variant::Trapdoor> : Defaults {
    static constexpr std::string_view Name = "trapdoor";
    static constexpr std::string_view StartFen = StandardFen;
    static constexpr int Doors = 12;
};

// Whether the variant fields any of these pieces, so a caller can skip work no
// piece on its board could do.
template <Variant V> inline constexpr bool HasAny(std::span<const Piece> ps) {
    for (Piece p : ps)
        if (IndexOf(Ruleset<V>::pieces, p) >= 0)
            return true;
    return false;
}

} // namespace Tilted
