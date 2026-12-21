// Implementation unit for Position: out-of-line member definitions plus
// the explicit instantiations, so function bodies stay out of the BMI and
// editing them doesn't force importers to rebuild.
module Position;

import std;
import Zobrist;

namespace Tilted {

template <Variant V>
void Castles<V>::arrangeCastling(const std::array<Square, 2> &kings,
                                 const std::array<Square, 2> &kingRooks,
                                 const std::array<Square, 2> &queenRooks) {
    kingFrom = kings;
    kingRookFrom = kingRooks;
    queenRookFrom = queenRooks;

    kingSafeMask = {};
    queenSafeMask = {};
    kingOccMask = {};
    queenOccMask = {};
    rightsChange.fill(0);
    castleRights[0] = 0;

    // between() is open, and both ends of a castling run are part of it.
    const auto span = [](Square a, Square b) {
        return Bits<V>::between(a, b) | Bits<V>::squareToBitboard(a) |
               Bits<V>::squareToBitboard(b);
    };

    for (const Color c : {Black, White})
        for (const bool kingside : {true, false}) {
            const Square king = kingFrom[c];
            const Square rook = kingside ? kingRookFrom[c] : queenRookFrom[c];
            const CastleSide &to = (kingside ? kingSide : queenSide)[c];
            if (king == Bits<V>::noSquare() || rook == Bits<V>::noSquare())
                continue;

            const Bits<V> path = span(king, to.kingTo);
            const Bits<V> clear = (path | span(rook, to.rookTo)) &
                                  ~(Bits<V>::squareToBitboard(king) |
                                    Bits<V>::squareToBitboard(rook));

            (kingside ? kingSafeMask : queenSafeMask)[c] = path;
            (kingside ? kingOccMask : queenOccMask)[c] = clear;

            const std::size_t slot = 2 * (White - c) + !kingside;
            const std::uint8_t bit = 1 << slot;

            rightsChange[king] |= bit;
            rightsChange[rook] |= bit;
            castleRights[0] |= bit;
        }
}

template <Variant V>
    requires(Ruleset<V>::Supported)
int Position<V>::pieceAt(const Square &s) const {
    for (std::size_t t = 0; t < Ruleset<V>::Types; ++t)
        if (pieces[t].test(s))
            return static_cast<int>(t);
    return -1;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
bool Position<V>::insufficient() const
    requires(Ruleset<V>::Insufficient != 0)
{
    const Bits<V> royals = pieces[Ruleset<V>::Royal];

    constexpr auto minors = std::to_array({Piece::Knight, Piece::Bishop});
    const Bits<V> minor = anyOf<minors>();

    // Rule 2 spares nothing: a bared king loses at Shatranj and a check wins at
    // three-check, so KN and KB keep their winning chances there.
    constexpr std::size_t spare = Ruleset<V>::Insufficient == 1;

    return (occupied() & ~royals & ~minor).empty() && minor.count() <= spare;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
Bits<V> Position<V>::isAttacked(const Square &s, const Color &c) const {
    constexpr std::size_t M = Ruleset<V>::Dims.ranks, N = Ruleset<V>::Dims.cols;
    const Bits<V> occ = occupied(), army = sides[c];
    Bits<V> attackers{};

    // A piece on t attacks s just when the other side's on s would attack t.
    Util::StaticFor<std::tuple_size_v<decltype(Attacks::Shapes)>>(
        [&]<std::size_t I>() {
            constexpr auto shape = std::get<I>(Attacks::Shapes);
            if constexpr (HasAny<V>(shape))
                attackers |= Attacks::PieceAttacks<shape[0]>(
                                 static_cast<Color>(!c), s, occ) &
                             anyOf<shape>() & army;
        });

    if constexpr (HasAny<V>(Attacks::XiangqiHorseLike))
        for (Bits<V> b = anyOf<Attacks::XiangqiHorseLike>() & army &
                         Attacks::KnightAttacks<M, N>(s);
             !b.empty();) {
            const Square from = b.popLeastSquare();
            if (Attacks::XiangqiHorseAttacks(from, occ).test(s))
                attackers |= Bits<V>::squareToBitboard(from);
        }

    if constexpr (HasAny<V>(Attacks::GrasshopperLike))
        for (Bits<V> b = anyOf<Attacks::GrasshopperLike>() & army;
             !b.empty();) {
            const Square from = b.popLeastSquare();
            if (Attacks::GrasshopperAttacks(from, occ).test(s))
                attackers |= Bits<V>::squareToBitboard(from);
        }

    return attackers;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
bool Position<V>::onHill(const Color &c) const
    requires(!Ruleset<V>::Hill.empty())
{
    return !(those(c, Ruleset<V>::Royal) & Ruleset<V>::Hill).empty();
}

template <Variant V>
    requires(Ruleset<V>::Supported)
Bits<V> Position<V>::isChecked(const Color &c) const
    requires(Ruleset<V>::Royal >= 0)
{
    const Bits<V> royal = those(c, Ruleset<V>::Royal);

    // A side holding no royal cannot be checked -- Horde's White is a kingless
    // pawn swarm.
    if (royal.empty())
        return {};

    return isAttacked(royal.leastSquare(), static_cast<Color>(!c));
}

template <Variant V>
    requires(Ruleset<V>::Supported)
bool Position<V>::onlyPawns() const
    requires(IndexOf(Ruleset<V>::pieces, Piece::Pawn) >= 0)
{
    Bits<V> spared = pieces[IndexOf(Ruleset<V>::pieces, Piece::Pawn)];
    if constexpr (Ruleset<V>::Royal >= 0)
        spared |= pieces[Ruleset<V>::Royal];
    return (occupied() & ~spared).empty();
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::empty() {
    pieces = {};
    sides = {};
    toMove = Black;

    hashes = {};
    halfMoves = {};
    plays = {};
    clock = 0;
    firstPly = 0;

    checks = {};
    pockets = {};
    bricks = {};
    points = {};
    if constexpr (Ruleset<V>::EnPassant)
        enPassant.fill(Bits<V>::noSquare());
    castles = {};

    // beginZobrist();
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::setStartPos() {
    readFen(Ruleset<V>::StartFen);
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::readFen(std::string_view fen) {
    empty();
    constexpr std::size_t stride = Bits<V>::innerCols();

    // A missing field reads as "", and every field defaults on that.
    const auto next = [&fen] {
        constexpr std::string_view blanks = " \t\r\n";
        fen.remove_prefix(std::min(fen.find_first_not_of(blanks), fen.size()));
        const std::string_view field =
            fen.substr(0, std::min(fen.find_first_of(blanks), fen.size()));
        fen.remove_prefix(field.size());
        return field;
    };

    // FEN reads rank 8 first and so does this numbering: the walk runs forward.
    const std::string_view board = next();
    std::size_t rank = 0, file = 0;
    for (std::size_t i = 0; i < board.size(); ++i) {
        const char c = board[i];

        if (c == '/') {
            ++rank;
            file = 0;
            continue;
        }

        if (c >= '0' && c <= '9') {
            // A run reaches two digits once a board is ten or more wide.
            std::size_t run = 0;
            for (; i < board.size() && board[i] >= '0' && board[i] <= '9'; ++i)
                run = run * 10 + static_cast<std::size_t>(board[i] - '0');
            --i;
            file += run;
            continue;
        }

        // Marks such as Crazyhouse's ~ take no square.
        const bool white = c >= 'A' && c <= 'Z';
        if (!white && !(c >= 'a' && c <= 'z'))
            continue;

        const int type = static_cast<int>(Ruleset<V>::Letters.find(
            white ? c : static_cast<char>(c - ('a' - 'A'))));
        // A piece the variant lacks, or one off the board, is left out.
        if (type >= 0 && rank < Bits<V>::ranks() && file < Bits<V>::cols()) {
            const Square s = rank * stride + file;
            pieces[type].toggle(s);
            sides[white ? White : Black].toggle(s);
        }
        ++file;
    }

    toMove = next().starts_with('b') ? Black : White;

    const std::string_view rights = next();
    if constexpr (Ruleset<V>::Castling) {
        constexpr int rook = IndexOf(Ruleset<V>::pieces, Piece::Rook);
        std::array<Square, 2> kings, kingRooks, queenRooks;
        kings.fill(Bits<V>::noSquare());
        kingRooks = queenRooks = kings;

        // Horde's White has no king to castle, and a king off its home rank
        // has no rights to read.
        for (const Color c : {Black, White}) {
            const Bits<V> royal = those(c, Ruleset<V>::Royal);
            const Square home = Castles<V>::kingSide[c].rookHome;
            if (!royal.empty() && royal.leastSquare() / stride == home / stride)
                kings[c] = royal.leastSquare();
        }

        // Any letter but K and Q names its rook's file, as Shredder-FEN does;
        // files k and q, on boards that wide, lose to X-FEN's meaning.
        for (const char letter : rights) {
            const bool white = letter >= 'A' && letter <= 'Z';
            const Color c = white ? White : Black;
            const char upper =
                white ? letter : static_cast<char>(letter - ('a' - 'A'));
            const Square king = kings[c];
            if (king == Bits<V>::noSquare())
                continue;

            Square s;
            bool kingside;
            if (upper == 'K' || upper == 'Q') {
                kingside = upper == 'K';
                s = castlingRook(c, kingside, king);
            } else {
                const std::size_t file = static_cast<std::size_t>(upper - 'A');
                if (file >= Bits<V>::cols())
                    continue;
                s = king - king % stride + file;
                kingside =
                    (s > king) == (Castles<V>::kingSide[c].rookHome > king);
            }

            if (those(c, rook).test(s))
                (kingside ? kingRooks : queenRooks)[c] = s;
        }

        castles.arrangeCastling(kings, kingRooks, queenRooks);
    }

    const std::string_view passed = next();
    if constexpr (Ruleset<V>::EnPassant) {
        constexpr int pawn = IndexOf(Ruleset<V>::pieces, Piece::Pawn);
        const Square s = Bits<V>::algebraicToSquare(passed);
        // The pawn that jumped stands one step past the square it skipped;
        // off the board, the unsigned step wraps and fails the bound.
        const Square jumped = toMove == White ? s + stride : s - stride;
        if (s != Bits<V>::noSquare() && jumped < Bits<V>::noSquare() &&
            those(static_cast<Color>(!toMove), pawn).test(jumped) &&
            !occupied().test(s))
            enPassant[0] = s;
    }

    // A quarter of int's range leaves room to double the move number.
    const auto count = [](std::string_view field, int least) {
        int n = 0;
        const char *const last = field.data() + field.size();
        const auto [stop, error] = std::from_chars(field.data(), last, n);
        const bool valid = error == std::errc{} && stop == last && n >= least &&
                           n <= std::numeric_limits<int>::max() / 4;
        return valid ? n : least;
    };
    halfMoves[0] = count(next(), 0);
    firstPly = 2 * (count(next(), 1) - 1) + (toMove == Black);

    beginZobrist();
}

template <Variant V>
    requires(Ruleset<V>::Supported)
std::string Position<V>::makeFen() const {
    constexpr std::size_t stride = Bits<V>::innerCols();

    // Each piece is visited once, rather than each square asking every type.
    std::array<char, Bits<V>::ranks() * stride> board{};
    for (std::size_t t = 0; t < Ruleset<V>::Types; ++t) {
        const char glyph = Ruleset<V>::Letters[t];
        for (Bits<V> b = pieces[t] & sides[White]; !b.empty();)
            board[b.popLeastSquare()] = glyph;
        for (Bits<V> b = pieces[t] & sides[Black]; !b.empty();)
            board[b.popLeastSquare()] = static_cast<char>(glyph + ('a' - 'A'));
    }

    std::string fen;
    fen.reserve(Bits<V>::ranks() * (Bits<V>::cols() + 1) + 32);

    // At most 64 files, so a run of empty squares has at most two digits.
    const auto run = [&fen](std::size_t n) {
        if (n >= 10)
            fen += static_cast<char>('0' + n / 10);
        if (n)
            fen += static_cast<char>('0' + n % 10);
    };

    for (Square r = 0; r < Bits<V>::ranks(); ++r) {
        std::size_t empties = 0;
        for (Square f = 0; f < Bits<V>::cols(); ++f) {
            const char glyph = board[r * stride + f];
            if (!glyph) {
                ++empties;
                continue;
            }
            run(empties);
            empties = 0;
            fen += glyph;
        }
        run(empties);
        if (r + 1 < Bits<V>::ranks())
            fen += '/';
    }

    fen += toMove == White ? " w " : " b ";

    if constexpr (Ruleset<V>::Castling)
        fen += castleString(castles.castleRights[clock]);
    else
        fen += '-';

    fen += ' ';

    if constexpr (Ruleset<V>::EnPassant)
        fen += enPassant[clock] == Bits<V>::noSquare()
                   ? std::string("-")
                   : Bits<V>::squareToAlgebraic(enPassant[clock]);
    else
        fen += '-';

    std::format_to(std::back_inserter(fen), " {} {}", sinceReset(), fullMove());
    return fen;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
Square Position<V>::castlingRook(const Color &c, bool kingside,
                                 Square king) const
    requires(Ruleset<V>::Castling)
{
    constexpr int rook = IndexOf(Ruleset<V>::pieces, Piece::Rook);
    const Square home =
        (kingside ? Castles<V>::kingSide : Castles<V>::queenSide)[c].rookHome;
    const Bits<V> run =
        (Bits<V>::between(home, king) & Bits<V>::rankMask(home)) |
        Bits<V>::squareToBitboard(home);
    const Bits<V> rooks = run & those(c, rook);

    if (rooks.empty())
        return home;
    return home < king ? rooks.leastSquare() : rooks.mostSquare();
}

// X-FEN: K or Q while that names the castling rook, else the rook's file.
template <Variant V>
    requires(Ruleset<V>::Supported)
std::string Position<V>::castleString(std::uint8_t mask) const
    requires(Ruleset<V>::Castling)
{
    std::string s;
    for (std::size_t slot = 0; slot < 4; ++slot) {
        if (!(mask & (1u << slot)))
            continue;

        const Color c = slot < 2 ? White : Black;
        const bool kingside = slot % 2 == 0;
        const Square rook =
            (kingside ? castles.kingRookFrom : castles.queenRookFrom)[c];
        const char letter =
            castlingRook(c, kingside, castles.kingFrom[c]) == rook
                ? (kingside ? 'K' : 'Q')
                : static_cast<char>('A' + rook % Bits<V>::innerCols());
        s += c == White ? letter : static_cast<char>(std::tolower(letter));
    }
    return s.empty() ? "-" : s;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
std::string Position<V>::moveUCI(const Move<V> &m, bool chess960) const {
    Square to = m.to();

    // On a shuffled rank the king's own landing can read as a one-step move.
    if constexpr (Ruleset<V>::Castling)
        if (chess960 && m.castling()) {
            const Color side =
                m.from() == castles.kingFrom[White] ? White : Black;
            to = to == Castles<V>::kingSide[side].kingTo
                     ? castles.kingRookFrom[side]
                     : castles.queenRookFrom[side];
        }

    std::string uci =
        Bits<V>::squareToAlgebraic(m.from()) + Bits<V>::squareToAlgebraic(to);

    if (m.ending() != m.moving())
        uci += static_cast<char>(Ruleset<V>::Letters[m.ending()] + ('a' - 'A'));

    return uci;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::print() {
    const std::array<std::string, 2> sideNames{"Black", "White"};
    PrintBoards(std::cout, sides, sideNames);

    std::array<std::string, Ruleset<V>::Types> typeNames;
    for (std::size_t t = 0; t < Ruleset<V>::Types; ++t)
        typeNames[t] =
            PieceNames[static_cast<std::size_t>(Ruleset<V>::pieces[t])];
    PrintBoards(std::cout, pieces, typeNames);

    const Move<V> last = lastPlayed();
    std::cout << "toMove     " << sideNames[toMove] << '\n'
              << "lastPlayed " << (last.data ? moveUCI(last) : "-") << '\n';

    if constexpr (Ruleset<V>::Castling)
        std::cout << "castling   " << castleString(castles.castleRights[clock])
                  << '\n';

    if constexpr (Ruleset<V>::EnPassant)
        std::cout << "enPassant  "
                  << (enPassant[clock] == Bits<V>::noSquare()
                          ? std::string("-")
                          : Bits<V>::squareToAlgebraic(enPassant[clock]))
                  << '\n';

    std::cout << "zobrist    " << std::hex << thisHash() << std::dec << '\n';
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::beginZobrist() {
    Hash h = 0;

    for (std::size_t t = 0; t < Ruleset<V>::Types; ++t) {
        for (Bits<V> b = pieces[t] & sides[Black]; !b.empty();)
            h ^= Zobrist::Piece<V>(Black, t, b.popLeastSquare());
        for (Bits<V> b = pieces[t] & sides[White]; !b.empty();)
            h ^= Zobrist::Piece<V>(White, t, b.popLeastSquare());
    }

    h ^= Zobrist::Turn() * toMove;

    if constexpr (Ruleset<V>::Castling)
        h ^= Zobrist::Castling(castles.castleRights[0]);

    if constexpr (Ruleset<V>::EnPassant) {
        if (enPassant[0] != Bits<V>::noSquare())
            h ^= Zobrist::EnPassant(enPassant[0] % Bits<V>::innerCols());
    }

    hashes[0] = h;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
int Position<V>::repetitions(int ply) const {
    const int reach = std::min(sinceReset(), clock);

    int reps = 1; // this occurrence
    for (int back = 2; back <= reach && reps < 3; back += 2)
        reps += (hashes[clock - back] == thisHash()) * (1 + (back < ply));

    return reps;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::forget() {
    hashes[0] = thisHash();
    halfMoves[0] = sinceReset();
    plays[0] = Move<V>::null(); // nothing left to unmake, as after a readFen

    if constexpr (Ruleset<V>::EnPassant)
        enPassant[0] = enPassant[clock];
    if constexpr (Ruleset<V>::Castling)
        castles.castleRights[0] = castles.castleRights[clock];

    firstPly += clock;
    clock = 0;
}

// Every field this writes is indexed by the new clock, which is what lets
// unmakeMove restore state by rewinding it.
template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::makeMove(const Move<V> &m) {
    const Square start = m.from(), end = m.to();
    const int moving = m.moving(), ending = m.ending();
    const Color enemy = static_cast<Color>(!toMove);

    // Index grows toward White's home rank, so a mover's own side is +stride.
    const std::size_t stride = Bits<V>::innerCols();

    ++clock;

    plays[clock] = m;
    hashes[clock] = hashes[clock - 1] ^ Zobrist::Turn();

    if (m.capturing()) {
        // An en-passant victim stands beside the pawn, not under it.
        Square step = 0;
        if constexpr (Ruleset<V>::EnPassant)
            step = static_cast<Square>(m.enPassant()) * stride;

        const Square target = end - step + 2 * step * toMove;

        pieces[m.victim()].toggle(target);
        sides[enemy].toggle(target);
        hashes[clock] ^= Zobrist::Piece<V>(enemy, m.victim(), target);
    }

    sides[toMove].toggle(start);
    sides[toMove].toggle(end);
    pieces[moving].toggle(start);
    pieces[ending].toggle(end);

    hashes[clock] ^= Zobrist::Piece<V>(toMove, moving, start) ^
                     Zobrist::Piece<V>(toMove, ending, end);

    if constexpr (Ruleset<V>::EnPassant) {
        // Whatever right the previous ply granted expires now, taken or not.
        if (const Square last = enPassant[clock - 1];
            last != Bits<V>::noSquare())
            hashes[clock] ^= Zobrist::EnPassant(last % stride);

        enPassant[clock] = Bits<V>::noSquare();
        if (m.doublePush()) {
            enPassant[clock] = end - stride + 2 * stride * toMove;
            hashes[clock] ^= Zobrist::EnPassant(end % stride);
        }
    }

    bool reset = m.capturing();
    constexpr int pawn = IndexOf(Ruleset<V>::pieces, Piece::Pawn);
    if constexpr (pawn >= 0)
        reset |= moving == pawn;
    halfMoves[clock] = reset ? 0 : halfMoves[clock - 1] + 1;

    if constexpr (Ruleset<V>::Castling) {
        static_assert(IndexOf(Ruleset<V>::pieces, Piece::Rook) >= 0,
                      "castling needs a rook");
        constexpr int rook = IndexOf(Ruleset<V>::pieces, Piece::Rook);

        std::uint8_t &rights = castles.castleRights[clock];
        rights = castles.castleRights[clock - 1];

        if (const std::uint8_t change =
                castles.rightsChange[start] | castles.rightsChange[end];
            change & rights) {
            hashes[clock] ^= Zobrist::Castling(rights);
            rights &= ~change;
            hashes[clock] ^= Zobrist::Castling(rights);
        }

        if (m.castling()) {
            const bool kingside = end == Castles<V>::kingSide[toMove].kingTo;
            const Square rookFrom = kingside ? castles.kingRookFrom[toMove]
                                             : castles.queenRookFrom[toMove];
            const Square rookTo = kingside
                                      ? Castles<V>::kingSide[toMove].rookTo
                                      : Castles<V>::queenSide[toMove].rookTo;

            sides[toMove].toggle(rookFrom);
            sides[toMove].toggle(rookTo);
            pieces[rook].toggle(rookFrom);
            pieces[rook].toggle(rookTo);

            hashes[clock] ^= Zobrist::Piece<V>(toMove, rook, rookFrom) ^
                             Zobrist::Piece<V>(toMove, rook, rookTo);
        }
    }

    toMove = enemy;
}

template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::unmakeMove() {
    const Move<V> m = lastPlayed();

    const Square start = m.from(), end = m.to();
    const int moving = m.moving(), ending = m.ending();
    const std::size_t stride = Bits<V>::innerCols();

    toMove = static_cast<Color>(!toMove);
    const Color enemy = static_cast<Color>(!toMove);

    sides[toMove].toggle(start);
    sides[toMove].toggle(end);
    pieces[moving].toggle(start);
    pieces[ending].toggle(end);

    if (m.capturing()) {
        Square step = 0;
        if constexpr (Ruleset<V>::EnPassant)
            step = static_cast<Square>(m.enPassant()) * stride;

        const Square target = end - step + 2 * step * toMove;

        pieces[m.victim()].toggle(target);
        sides[enemy].toggle(target);
    }

    if constexpr (Ruleset<V>::Castling)
        if (m.castling()) {
            constexpr int rook = IndexOf(Ruleset<V>::pieces, Piece::Rook);

            const bool kingside = end == Castles<V>::kingSide[toMove].kingTo;
            const Square rookFrom = kingside ? castles.kingRookFrom[toMove]
                                             : castles.queenRookFrom[toMove];
            const Square rookTo = kingside
                                      ? Castles<V>::kingSide[toMove].rookTo
                                      : Castles<V>::queenSide[toMove].rookTo;

            sides[toMove].toggle(rookFrom);
            sides[toMove].toggle(rookTo);
            pieces[rook].toggle(rookFrom);
            pieces[rook].toggle(rookTo);
        }

    --clock;
}

// A null move: the turn changes hands and the board is untouched. Passing still
// forfeits the en-passant right, so that key leaves the hash with it.
template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::passMove() {
    ++clock;

    plays[clock] = Move<V>::null();
    hashes[clock] = hashes[clock - 1] ^ Zobrist::Turn();
    halfMoves[clock] = halfMoves[clock - 1] + 1;

    if constexpr (Ruleset<V>::Castling)
        castles.castleRights[clock] = castles.castleRights[clock - 1];

    if constexpr (Ruleset<V>::EnPassant) {
        if (const Square last = enPassant[clock - 1];
            last != Bits<V>::noSquare())
            hashes[clock] ^= Zobrist::EnPassant(last % Bits<V>::innerCols());
        enPassant[clock] = Bits<V>::noSquare();
    }

    toMove = static_cast<Color>(!toMove);
}

// Nothing to restore: every field but toMove is indexed by the clock.
template <Variant V>
    requires(Ruleset<V>::Supported)
void Position<V>::unpassMove() {
    toMove = static_cast<Color>(!toMove);
    --clock;
}

// The variants that castle: Castles bodies live here too, so other TUs need
// these symbols emitted.
template struct Castles<Variant::Chess>;
template struct Castles<Variant::Horde>;
template struct Castles<Variant::KingOfTheHill>;
template struct Castles<Variant::Paradigm>;
template struct Castles<Variant::XXL>;
template struct Castles<Variant::Gothic>;

template class Position<Variant::Chess>;
template class Position<Variant::Antichess>;
template class Position<Variant::Horde>;
template class Position<Variant::KingOfTheHill>;
template class Position<Variant::Chaturanga>;
template class Position<Variant::Paradigm>;
template class Position<Variant::XXL>;
template class Position<Variant::Gothic>;

} // namespace Tilted
