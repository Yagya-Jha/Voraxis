#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/board.h"
#include "../src/evaluate.h"
#include "../src/movegen.h"
#include "../src/search.h"
#include "../src/see.h"
#include "../src/threadpool.h"

using namespace Voraxis;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (!(cond)) {                                                        \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " "      \
                      << (msg) << "\n";                                       \
            g_failed++;                                                       \
            return;                                                           \
        }                                                                     \
    } while (0)

#define PASS_TEST(name)                                                       \
    do {                                                                      \
        g_passed++;                                                           \
        std::cout << "[PASS] " << (name) << "\n";                             \
    } while (0)

static std::string flipFEN(const std::string& fen) {
    std::istringstream iss(fen);
    std::string boardPart, side, castling, ep;
    int halfmove = 0, fullmove = 1;
    iss >> boardPart >> side >> castling >> ep >> halfmove >> fullmove;

    std::vector<std::string> ranks;
    std::stringstream ss(boardPart);
    std::string r;
    while (std::getline(ss, r, '/')) {
        std::string flipped;
        for (char c : r) {
            if (std::isupper(static_cast<unsigned char>(c))) {
                flipped += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            } else if (std::islower(static_cast<unsigned char>(c))) {
                flipped += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            } else {
                flipped += c;
            }
        }
        ranks.push_back(flipped);
    }

    std::string out;
    for (int i = static_cast<int>(ranks.size()) - 1; i >= 0; --i) {
        out += ranks[i];
        if (i > 0) out += '/';
    }

    out += (side == "w") ? " b " : " w ";

    std::string flippedCastling;
    if (castling.find('k') != std::string::npos) flippedCastling += 'K';
    if (castling.find('q') != std::string::npos) flippedCastling += 'Q';
    if (castling.find('K') != std::string::npos) flippedCastling += 'k';
    if (castling.find('Q') != std::string::npos) flippedCastling += 'q';
    if (flippedCastling.empty()) flippedCastling = "-";
    out += flippedCastling + " ";

    if (ep != "-" && ep.size() == 2) {
        char file = ep[0];
        char rank = static_cast<char>('1' + ('8' - ep[1]));
        out += file;
        out += rank;
    } else {
        out += "-";
    }

    out += " " + std::to_string(halfmove) + " " + std::to_string(fullmove);
    return out;
}

static bool walkVerifyHashesAndCheck(Board& board, int depth, int& nodesChecked) {
    if (board.zobristKey != board.computeZobrist()) {
        std::cerr << "Zobrist mismatch at FEN " << board.getFEN() << "\n";
        return false;
    }
    if (board.pawnKey != board.computePawnKey()) {
        std::cerr << "PawnKey mismatch at FEN " << board.getFEN() << "\n";
        return false;
    }
    nodesChecked++;
    if (depth == 0) return true;

    Movegen::MoveList moves;
    Movegen::generateLegalMoves(board, moves);
    int opp = board.getSideToMove() ^ 1;
    for (int i = 0; i < moves.count; ++i) {
        const Move& m = moves[i];
        bool predCheck = Movegen::givesCheck(board, m);
        board.applyMove(m);
        bool actualCheck = Movegen::inCheck(board, opp);
        if (predCheck != actualCheck) {
            std::cerr << "givesCheck mismatch on " << m.toUCI()
                      << " pred=" << predCheck << " actual=" << actualCheck
                      << " childFEN=" << board.getFEN() << "\n";
            board.undoMove(m);
            return false;
        }
        if (!walkVerifyHashesAndCheck(board, depth - 1, nodesChecked)) {
            board.undoMove(m);
            return false;
        }
        board.undoMove(m);
        if (board.zobristKey != board.computeZobrist() || board.pawnKey != board.computePawnKey()) {
            std::cerr << "Undo hash mismatch on " << m.toUCI() << "\n";
            return false;
        }
    }

    if (!Movegen::inCheck(board, board.getSideToMove())) {
        board.makeNullMove();
        bool ok = (board.zobristKey == board.computeZobrist() &&
                   board.pawnKey == board.computePawnKey());
        board.undoNullMove();
        if (!ok || board.zobristKey != board.computeZobrist() ||
            board.pawnKey != board.computePawnKey()) {
            std::cerr << "Null move hash mismatch at " << board.getFEN() << "\n";
            return false;
        }
    }
    return true;
}

static void testIncrementalHashesAndGivesCheck() {
    const char* fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8"
    };
    int total = 0;
    for (const char* fen : fens) {
        Board b;
        CHECK(b.loadFEN(fen), fen);
        CHECK(walkVerifyHashesAndCheck(b, 2, total), std::string("walk failed for ") + fen);
    }
    std::cout << "  (verified " << total << " nodes for zobrist/pawnKey/nullMove/givesCheck)\n";
    PASS_TEST("incremental_hashes_and_gives_check");
}

static void testTTAndMovePacking() {
    CHECK(sizeof(Search::TTEntry) == 16, "TTEntry must be 16 bytes");
    CHECK(sizeof(Search::TTCluster) == 64, "TTCluster must be 64 bytes");

    for (int ply : {0, 1, 5, 25, 100}) {
        CHECK(Search::scoreFromTT(Search::scoreToTT(0, ply), ply) == 0, "0 cp roundtrip");
        CHECK(Search::scoreFromTT(Search::scoreToTT(345, ply), ply) == 345, "+cp roundtrip");
        CHECK(Search::scoreFromTT(Search::scoreToTT(-789, ply), ply) == -789, "-cp roundtrip");
        int tbw = Search::TB_WIN_SCORE - ply;
        int tbl = -Search::TB_WIN_SCORE + ply;
        CHECK(Search::scoreFromTT(Search::scoreToTT(tbw, ply), ply) == tbw, "TB win roundtrip");
        CHECK(Search::scoreFromTT(Search::scoreToTT(tbl, ply), ply) == tbl, "TB loss roundtrip");
        int mw = Search::MATE_SCORE - ply;
        int ml = -Search::MATE_SCORE + ply;
        CHECK(Search::scoreFromTT(Search::scoreToTT(mw, ply), ply) == mw, "mate win roundtrip");
        CHECK(Search::scoreFromTT(Search::scoreToTT(ml, ply), ply) == ml, "mate loss roundtrip");
        CHECK(Search::scoreToTT(Search::VALUE_NONE, ply) == Search::VALUE_NONE, "VALUE_NONE guard");
        CHECK(Search::scoreFromTT(Search::VALUE_NONE, ply) == Search::VALUE_NONE, "VALUE_NONE from guard");
    }

    const char* packFens[] = {
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"
    };
    for (const char* fen : packFens) {
        Board b;
        b.loadFEN(fen);
        Movegen::MoveList moves;
        Movegen::generateLegalMoves(b, moves);
        for (int i = 0; i < moves.count; ++i) {
            uint16_t packed = Search::packMove(moves[i]);
            CHECK(packed != 0, "packed legal move must be nonzero");
            Move unp = Search::unpackMove(packed, b);
            CHECK(unp == moves[i], "move pack/unpack equality");
            CHECK(unp.isCastling == moves[i].isCastling, "castling flag roundtrip");
            CHECK(unp.isEnPassant == moves[i].isEnPassant, "ep flag roundtrip");
            CHECK(unp.captured == moves[i].captured, "captured roundtrip");
            CHECK(unp.promotion == moves[i].promotion, "promotion roundtrip");
        }
    }

    Search::setTTSize(1);
    Search::clearTT();
    Board b;
    b.reset();
    Movegen::MoveList moves;
    Movegen::generateLegalMoves(b, moves);
    Move e2e4 = Move::fromUCI("e2e4", b);
    Move d2d4 = Move::fromUCI("d2d4", b);

    Search::storeTT(b.zobristKey, 10, 42, Search::TT_EXACT, e2e4, 0, 35, true);
    Search::TTData out;
    CHECK(Search::probeTT(b.zobristKey, out), "TT hit expected");
    CHECK(out.depth == 10 && out.score == 42 && out.flag() == Search::TT_EXACT && out.isPV(), "TT exact fields");
    CHECK(Search::unpackMove(out.move16, b) == e2e4, "TT move e2e4");

    // Shallower non-exact overwrite of same key must NOT clobber deeper TT_EXACT
    Search::storeTT(b.zobristKey, 4, 99, Search::TT_LOWERBOUND, d2d4, 0, 12, false);
    CHECK(Search::probeTT(b.zobristKey, out), "TT hit after shallower write");
    CHECK(out.depth == 10 && out.score == 42 && out.flag() == Search::TT_EXACT, "protected deeper TT_EXACT");
    CHECK(Search::unpackMove(out.move16, b) == e2e4, "preserved exact TT move");

    // Mate score stored at ply 5 must decode accurately at ply 3
    uint64_t mateKey = 0x123456789ABCDEF0ULL;
    Search::storeTT(mateKey, 8, Search::MATE_SCORE - 5, Search::TT_EXACT, Move(), 5, Search::VALUE_NONE, false);
    CHECK(Search::probeTT(mateKey, out), "TT mate hit");
    CHECK(Search::scoreFromTT(out.score, 3) == Search::MATE_SCORE - 3, "TT mate ply adjust");

    // Generation aging: age 4 entries, then store 5th key colliding on same cluster
    Search::clearTT();
    uint64_t baseKey = 0x0000000000010000ULL;
    size_t step = Search::ttClusterCount;
    for (int i = 0; i < 4; ++i) {
        Search::storeTT(baseKey + i * step, 12 - i, 10 + i, Search::TT_EXACT, e2e4, 0, 10, false);
    }
    Search::ttGen.fetch_add(8, std::memory_order_relaxed);
    // Oldest depth entry (i=3, depth=9) should be evicted first
    Search::storeTT(baseKey + 4 * step, 2, 77, Search::TT_LOWERBOUND, d2d4, 0, 5, false);
    CHECK(Search::probeTT(baseKey + 4 * step, out), "new key stored");
    CHECK(!Search::probeTT(baseKey + 3 * step, out), "weakest aged entry evicted");
    CHECK(Search::probeTT(baseKey + 0 * step, out), "deepest entry retained");

    PASS_TEST("tt_and_move_packing");
}

static Evaluate::EvalWeights makeDummyNonZeroWeights() {
    Evaluate::EvalWeights w;
    w.loadDefaults();

    w.tempoMG = 11;
    w.tempoEG = 7;

    w.isolatedOpenMG = -9;
    w.isolatedOpenEG = -6;
    w.backwardMG = -13;
    w.backwardEG = -8;
    for (int r = 0; r < 8; ++r) {
        w.phalanxMG[r] = 2 + r;
        w.phalanxEG[r] = 1 + r;
        w.connectedMG[r] = 3 + r;
        w.connectedEG[r] = 2 + r;
        w.candidatePassedMG[r] = 1 + 2 * r;
        w.candidatePassedEG[r] = 2 + 3 * r;
        w.passedFreeMG[r] = 2 + r;
        w.passedFreeEG[r] = 4 + 2 * r;
        w.passedBlockadedMG[r] = -(1 + r);
        w.passedBlockadedEG[r] = -(3 + r);
        w.stormUnblockedMG[r] = -(2 + (7 - r));
        w.stormBlockedMG[r] = -(1 + (7 - r) / 2);
    }
    w.passedFriendlyKingDistEG = -5;
    w.passedEnemyKingDistEG = 7;
    w.passedRookBehindFriendlyMG = 14;
    w.passedRookBehindFriendlyEG = 22;
    w.passedRookBehindEnemyMG = -12;
    w.passedRookBehindEnemyEG = -18;
    w.passedUnstoppableEG = 350;

    for (int i = 0; i < 28; ++i) {
        w.queenMobMG[i] = i - 10;
        w.queenMobEG[i] = 2 * (i - 10);
    }
    w.badBishopMG = -4;
    w.badBishopEG = -6;
    w.knightOutpostUnsupportedMG = 12;
    w.knightOutpostUnsupportedEG = 9;
    w.bishopOutpostSupportedMG = 17;
    w.bishopOutpostSupportedEG = 11;
    w.rookConnectedMG = 8;
    w.rookConnectedEG = 5;
    w.rookTrappedMG = -35;
    w.rookTrappedEG = -15;

    w.shelterRankMG[0] = 16;
    w.shelterRankMG[1] = 10;
    w.shelterRankMG[2] = 3;
    w.shelterRankMG[3] = -20;

    w.kingAttackWeight[0] = 3;
    w.kingAttackWeight[1] = 2;
    w.kingAttackWeight[2] = 4;
    w.kingAttackWeight[3] = 7;
    w.kingWeakRingWeight = 2;
    w.kingSafeCheckWeight[0] = 2;
    w.kingSafeCheckWeight[1] = 1;
    w.kingSafeCheckWeight[2] = 3;
    w.kingSafeCheckWeight[3] = 5;
    w.kingQueenlessDiscount = 60;
    w.kingDangerDiv = 40;
    w.kingMaxDanger = 500;

    w.threatPawnMinorMG = 30;
    w.threatPawnMinorEG = 25;
    w.threatPawnRookMG = 45;
    w.threatPawnRookEG = 35;
    w.threatPawnQueenMG = 60;
    w.threatPawnQueenEG = 50;
    w.threatMinorRookMG = 28;
    w.threatMinorRookEG = 22;
    w.threatMinorQueenMG = 42;
    w.threatMinorQueenEG = 30;
    w.threatRookQueenMG = 38;
    w.threatRookQueenEG = 26;
    w.threatHangingMG = 24;
    w.threatHangingEG = 20;
    w.threatPawnPushMG = 19;
    w.threatPawnPushEG = 12;

    w.spaceMG = 5;
    w.scaleOCBPure = 64;
    w.scaleOCBRooks = 96;
    w.scaleKRvKMinor = 96;
    w.mopupCmdWeight = 12;
    w.mopupProxWeight = 5;
    return w;
}

static const char* const EVAL_TEST_FENS[] = {
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    "8/8/4k3/3P4/2P5/8/4K3/8 w - - 0 1",
    "8/8/4k3/8/2p5/3p4/4K3/8 b - - 0 1",
    "r1bq1rk1/pp2ppbp/2np1np1/8/3NP3/2N1BP2/PPPQ2PP/R3KB1R w KQ - 3 9",
    "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1",
    "r2q1rk1/ppp2ppp/2n1bn2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQ1RK1 w - - 4 8",
    "8/5pk1/R5p1/7p/4P3/2r2P2/6PK/8 w - - 0 36",
    "8/k7/3p4/p2P1p2/P2P1P2/8/8/K7 w - - 0 1",
    "4r1k1/p4ppp/1p6/8/2R5/1P3P2/P5PP/6K1 w - - 0 25",
    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
    "6k1/5p1p/4p1p1/3pP3/3P4/4K1P1/5P1P/8 w - - 0 40",
    "r1b2rk1/2q1bppp/p2p1n2/np2p3/3PP3/2N2N2/PPB1QPPP/R1B2RK1 w - - 0 12",
    "5rk1/pp4pp/4p3/2R3Q1/3n4/2q4r/P1P2PPP/5RK1 b - - 0 22",
    // Backward, phalanx, connected, candidate passed, isolated open pawns
    "4k3/p4p2/6p1/3pP3/1pPP4/4P3/PP5P/4K3 w - - 0 1",
    // Trapped rook, connected rooks, bishop outpost, unsupported knight outpost
    "r1bq1r1k/ppp2ppp/2np4/3Nb3/2B1P3/5N2/PPP2PPP/2R2RK1 w - - 0 12",
    // Heavy king attack with storm pawns & threats/hanging pieces
    "r2q1rk1/pp3p2/2n2np1/3pN1Bp/3P2pP/2NBQ3/PPP2P2/2KR3R w - - 0 15",
    // Unstoppable passer
    "8/6k1/8/8/8/8/P7/4K3 w - - 0 1",
    // Wrong-color KBPvK
    "6k1/8/8/8/8/8/5B1P/6K1 w - - 0 1",
    // KQ vs K mop-up
    "k7/8/8/8/8/3Q4/4K3/8 w - - 0 1",
    // KBN vs K mop-up (light-squared bishop)
    "k7/8/8/8/8/3B4/3NK3/8 w - - 0 1",
    // KB vs KN low-material damping
    "8/8/4k3/3n4/3B4/4K3/8/8 w - - 0 1"
};

static void testEvalColorFlipSymmetry() {
    Evaluate::EvalWeights dummy = makeDummyNonZeroWeights();
    const Evaluate::EvalWeights& def = Evaluate::getDefaultWeights();

    for (const char* fen : EVAL_TEST_FENS) {
        Board b1, b2;
        CHECK(b1.loadFEN(fen), fen);
        std::string flipped = flipFEN(fen);
        CHECK(b2.loadFEN(flipped), flipped);

        int e1 = Evaluate::evaluate(b1, def, nullptr, nullptr);
        int e2 = Evaluate::evaluate(b2, def, nullptr, nullptr);
        if (e1 != -e2) {
            std::cerr << "Default asymmetry on FEN: " << fen << " (" << e1 << ") vs flipped: "
                      << flipped << " (" << e2 << ")\n";
        }
        CHECK(e1 == -e2, "eval color-flip symmetry (default weights)");

        int d1 = Evaluate::evaluate(b1, dummy, nullptr, nullptr);
        int d2 = Evaluate::evaluate(b2, dummy, nullptr, nullptr);
        if (d1 != -d2) {
            std::cerr << "Dummy asymmetry on FEN: " << fen << " (" << d1 << ") vs flipped: "
                      << flipped << " (" << d2 << ")\n";
        }
        CHECK(d1 == -d2, "eval color-flip symmetry (dummy non-zero weights)");
    }

    Board prot, unprot;
    prot.loadFEN("8/8/8/3P4/2P5/8/4K1k1/8 w - - 0 1");
    unprot.loadFEN("8/8/8/3P4/8/2P5/4K1k1/8 w - - 0 1");
    CHECK(Evaluate::evaluate(prot) > Evaluate::evaluate(unprot), "White protected passed pawn bonus");

    Board bprot, bunprot;
    bprot.loadFEN("8/4k1K1/8/2p5/3p4/8/8/8 b - - 0 1");
    bunprot.loadFEN("8/4k1K1/2p5/8/3p4/8/8/8 b - - 0 1");
    CHECK(Evaluate::evaluate(bprot) < Evaluate::evaluate(bunprot), "Black protected passed pawn bonus");

    PASS_TEST("eval_color_flip_symmetry");
}

static bool walkVerifyPawnHash(Board& board, int depth, Evaluate::PawnTable& pt, int& nodesChecked) {
    int cached = Evaluate::evaluate(board, &pt);
    int uncached = Evaluate::evaluate(board, nullptr);
    if (cached != uncached) {
        std::cerr << "PawnTable mismatch at " << board.getFEN()
                  << " cached=" << cached << " uncached=" << uncached << "\n";
        return false;
    }
    nodesChecked++;
    if (depth == 0) return true;

    Movegen::MoveList moves;
    Movegen::generateLegalMoves(board, moves);
    for (int i = 0; i < moves.count; ++i) {
        board.applyMove(moves[i]);
        bool ok = walkVerifyPawnHash(board, depth - 1, pt, nodesChecked);
        board.undoMove(moves[i]);
        if (!ok) return false;
    }
    return true;
}

static void testPawnHashConsistency() {
    Evaluate::PawnTable pt;
    pt.clear();

    // Ensure pawnless position (pawnKey == 0) never falsely matches cleared table
    Board kqk;
    kqk.loadFEN("k7/8/8/8/8/3Q4/4K3/8 w - - 0 1");
    CHECK(kqk.pawnKey == 0ULL, "pawnless pawnKey == 0");
    CHECK(Evaluate::evaluate(kqk, &pt) == Evaluate::evaluate(kqk, nullptr), "pawnless cache miss");
    CHECK(Evaluate::evaluate(kqk, &pt) == Evaluate::evaluate(kqk, nullptr), "pawnless cache hit");

    const char* fens[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"
    };
    int checked = 0;
    for (const char* fen : fens) {
        Board b;
        b.loadFEN(fen);
        CHECK(walkVerifyPawnHash(b, 2, pt, checked), std::string("pawn hash walk failed on ") + fen);
    }
    // Re-evaluate all test FENs against warm table
    for (const char* fen : EVAL_TEST_FENS) {
        Board b;
        b.loadFEN(fen);
        CHECK(Evaluate::evaluate(b, &pt) == Evaluate::evaluate(b, nullptr), "warm pawn hash mismatch");
        checked++;
    }
    std::cout << "  (verified " << checked << " nodes for PawnTable consistency)\n";
    PASS_TEST("pawn_hash_consistency");
}

static void testEvalTraceMatchesEvaluate() {
    Evaluate::EvalWeights dummy = makeDummyNonZeroWeights();
    const Evaluate::EvalWeights& def = Evaluate::getDefaultWeights();

    for (const char* fen : EVAL_TEST_FENS) {
        Board b;
        CHECK(b.loadFEN(fen), fen);

        Evaluate::EvalTrace tDef;
        int eDef = Evaluate::evaluate(b, def, nullptr, &tDef);
        int fromDef = Evaluate::evaluateFromTrace(tDef, def);
        CHECK(eDef == fromDef, std::string("trace mismatch (default) at ") + fen);
        int catMG = tDef.catMatPstMG + tDef.catPawnsMG + tDef.catPassedMG + tDef.catMobilityMG +
                    tDef.catPiecesMG + tDef.catKingSafetyMG + tDef.catThreatsMG + tDef.catSpaceMG + tDef.catTempoMG;
        int catEG = tDef.catMatPstEG + tDef.catPawnsEG + tDef.catPassedEG + tDef.catMobilityEG +
                    tDef.catPiecesEG + tDef.catThreatsEG + tDef.catTempoEG;
        CHECK(catMG == tDef.totalMG && catEG == tDef.totalEG, "category sum matches totalMG/EG");

        Evaluate::EvalTrace tDummy;
        int eDummy = Evaluate::evaluate(b, dummy, nullptr, &tDummy);
        int fromDummy = Evaluate::evaluateFromTrace(tDummy, dummy);
        CHECK(eDummy == fromDummy, std::string("trace mismatch (dummy) at ") + fen);
        int dCatMG = tDummy.catMatPstMG + tDummy.catPawnsMG + tDummy.catPassedMG + tDummy.catMobilityMG +
                     tDummy.catPiecesMG + tDummy.catKingSafetyMG + tDummy.catThreatsMG + tDummy.catSpaceMG + tDummy.catTempoMG;
        int dCatEG = tDummy.catMatPstEG + tDummy.catPawnsEG + tDummy.catPassedEG + tDummy.catMobilityEG +
                     tDummy.catPiecesEG + tDummy.catThreatsEG + tDummy.catTempoEG;
        CHECK(dCatMG == tDummy.totalMG && dCatEG == tDummy.totalEG, "dummy category sum matches totalMG/EG");
    }

    PASS_TEST("eval_trace_matches_evaluate");
}

static void testEndgameScalingChecks() {
    Board b;
    // Wrong-color KBPvK: White light-squared bishop (g2: f+r=7, light) + h-pawn (h8: dark)
    b.loadFEN("6k1/8/8/8/8/8/6BP/6K1 w - - 0 1");
    CHECK(Evaluate::evaluate(b) == 0, "White wrong-color KBPvK draw");
    // Black wrong-color KBPvK: Black light-squared bishop (b7: f+r=7, light) + a-pawn (a1: dark)
    b.loadFEN("6k1/1b6/8/8/8/8/p7/1K6 b - - 0 1");
    CHECK(Evaluate::evaluate(b) == 0, "Black wrong-color KBPvK draw");
    // Right-color KBPvK: White dark-squared bishop (f2: f+r=6, dark) + h-pawn (h8: dark)
    b.loadFEN("7k/8/8/8/8/8/5B1P/6K1 w - - 0 1");
    CHECK(Evaluate::evaluate(b) > 0, "Right-color KBPvK not zeroed");

    // KQ vs K mop-up prefers corner over center
    Board corner, center;
    corner.loadFEN("k7/8/8/8/8/3Q4/4K3/8 w - - 0 1");
    center.loadFEN("8/8/8/4k3/8/3Q4/4K3/8 w - - 0 1");
    CHECK(Evaluate::evaluate(corner) > Evaluate::evaluate(center), "KQ vs K prefers corner");

    // KBN vs K mop-up prefers bishop-color corner (light bishop on d3 -> a8 matching, h8 wrong)
    Board kbnRight, kbnWrong;
    kbnRight.loadFEN("k7/8/8/8/8/3B4/3NK3/8 w - - 0 1");
    kbnWrong.loadFEN("7k/8/8/8/8/3B4/3NK3/8 w - - 0 1");
    CHECK(Evaluate::evaluate(kbnRight) > Evaluate::evaluate(kbnWrong), "KBN vs K prefers matching corner");

    // KB vs KN damping
    b.loadFEN("8/8/4k3/3n4/3B4/4K3/8/8 w - - 0 1");
    CHECK(std::abs(Evaluate::evaluate(b)) < 50, "KB vs KN damped");

    // KNN vs K damping
    b.loadFEN("8/8/4k3/8/3NN3/4K3/8/8 w - - 0 1");
    CHECK(Evaluate::evaluate(b) == 0, "KNN vs K damped to 0");

    // 50-move rule damping helper & qsearch stand-pat
    CHECK(Search::dampFiftyMove(400, 0) == 400, "damp 0");
    CHECK(Search::dampFiftyMove(400, 19) == 400, "damp 19");
    CHECK(Search::dampFiftyMove(400, 60) == 280, "damp 60");
    CHECK(Search::dampFiftyMove(400, 100) == 200, "damp 100");
    CHECK(Search::dampFiftyMove(-400, 100) == -200, "damp neg 100");
    CHECK(Search::dampFiftyMove(29000, 100) == 29000, "damp TB win untouched");

    Board q0, q60;
    q0.loadFEN("4k3/8/8/8/8/8/4Q3/4K3 w - - 0 1");
    q60.loadFEN("4k3/8/8/8/8/8/4Q3/4K3 w - - 60 30");
    Search::clearTT();
    Search::SearchWorker w(0);
    w.board = q0;
    int s0 = w.quiescence(-Search::MATE_SCORE, Search::MATE_SCORE, 1);
    Search::clearTT();
    w.board = q60;
    int s60 = w.quiescence(-Search::MATE_SCORE, Search::MATE_SCORE, 1);
    CHECK(s60 < s0 && s60 > 0, "qsearch stand-pat applies 50-move damping");

    PASS_TEST("endgame_scaling_checks");
}

static void testSEEConsistency() {
    Board b;
    // Hanging pawn
    b.loadFEN("4k3/8/8/3p4/4P3/8/8/4K3 w - - 0 1");
    Move m = Move::fromUCI("e4d5", b);
    CHECK(SEE::evaluate(b, m) == 100, "hanging pawn capture");
    CHECK(SEE::seeGE(b, m, 100) && !SEE::seeGE(b, m, 101), "seeGE boundary hanging");

    // X-ray rook battery
    b.loadFEN("4k3/8/3r4/3r4/8/3R4/3R4/4K3 w - - 0 1");
    m = Move::fromUCI("d3d5", b);
    CHECK(SEE::evaluate(b, m) == 500, "rook battery wins rook");

    // Losing queen takes defended pawn
    b.loadFEN("4k3/8/4p3/3p4/8/8/3Q4/4K3 w - - 0 1");
    m = Move::fromUCI("d2d5", b);
    CHECK(SEE::evaluate(b, m) == -800, "QxdefendedP = -800");
    CHECK(!SEE::seeGE(b, m, 0) && SEE::seeGE(b, m, -800), "seeGE losing queen");

    // Castling is 0
    b.loadFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
    m = Move::fromUCI("e1g1", b);
    CHECK(SEE::evaluate(b, m) == 0 && SEE::seeGE(b, m, 0) && !SEE::seeGE(b, m, 1), "castling SEE");

    // Recapture promotion: White Nxd1 (320), Black cxd1=Q (+300+800), White Rxd1 (+900) => +120
    b.loadFEN("3R3k/8/8/8/8/4N3/2p5/3b3K w - - 0 1");
    m = Move::fromUCI("e3d1", b);
    int promoSee = SEE::evaluate(b, m);
    CHECK(promoSee == 120, "Nxd1 then cxd1=Q then Rxd1 = 320+100-300 = +120");
    CHECK(SEE::seeGE(b, m, 120) && !SEE::seeGE(b, m, 121), "promo recapture seeGE boundary");

    // Fuzz across diverse positions and thresholds
    const char* fens[] = {
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1",
        "rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3",
        "3R3k/8/8/8/8/4N3/2p5/3b3K w - - 0 1"
    };
    const int thresholds[] = {-900, -500, -300, -100, -50, -1, 0, 1, 50, 100, 120, 121, 300, 301, 500, 900};
    int movesChecked = 0;
    for (const char* fen : fens) {
        b.loadFEN(fen);
        Movegen::MoveList moves;
        Movegen::generateLegalMoves(b, moves);
        for (int i = 0; i < moves.count; ++i) {
            int val = SEE::evaluate(b, moves[i]);
            for (int t : thresholds) {
                CHECK(SEE::seeGE(b, moves[i], t) == (val >= t), "seeGE mismatch vs evaluate");
            }
            CHECK(SEE::seeGE(b, moves[i], val) == true, "seeGE(val)");
            CHECK(SEE::seeGE(b, moves[i], val + 1) == false, "seeGE(val+1)");
            movesChecked++;
        }
    }
    std::cout << "  (fuzzed " << movesChecked << " moves x 18 thresholds for SEE::seeGE)\n";
    PASS_TEST("see_evaluate_and_seege");
}

static void testRepetitionAndFiftyMoveAndPseudoLegal() {
    // 1. Repetition across null-move boundary must NOT draw
    Board b;
    b.reset();
    b.applyMove(Move::fromUCI("g1f3", b));
    b.applyMove(Move::fromUCI("g8f6", b));
    b.makeNullMove();
    b.applyMove(Move::fromUCI("f6g8", b));
    b.applyMove(Move::fromUCI("f3g1", b));
    // Side to move differs after null move, and even after another real cycle:
    CHECK(!b.isRepetition(4), "no repetition across null move");

    // 2. 1 pre-root + 1 in-search occurrence must NOT draw
    b.reset();
    b.applyMove(Move::fromUCI("g1f3", b));
    b.applyMove(Move::fromUCI("g8f6", b));
    b.applyMove(Move::fromUCI("f3g1", b));
    b.applyMove(Move::fromUCI("f6g8", b)); // startpos repeated once in game history (2-fold)
    CHECK(!b.isThreefoldRepetition(), "2-fold in history is not 3-fold");
    // Now simulate search starting here (ply=0) playing Nf3 Nf6 Ng1 Ng8 -> wait, let's test pre-root + in-search:
    b.reset();
    b.applyMove(Move::fromUCI("g1f3", b)); // P1 (pre-root)
    b.applyMove(Move::fromUCI("g8f6", b)); // root (ply=0)
    // In search: play Nf3? No, white pawn/knight back: Ng1 Ng8 Nf3 -> returns to P1 at ply=3
    b.applyMove(Move::fromUCI("f3g1", b)); // ply=1
    b.applyMove(Move::fromUCI("f6g8", b)); // ply=2
    b.applyMove(Move::fromUCI("g1f3", b)); // ply=3 (P1 was at ply=-1, i=4 >= ply=3)
    CHECK(!b.isRepetition(3), "1 pre-root + 1 in-search must not draw");

    // 3. 2-fold strictly inside search tree MUST draw
    b.applyMove(Move::fromUCI("g8f6", b)); // ply=4 (root was ply=0, i=4 >= 4 -> still 2-fold incl root)
    b.applyMove(Move::fromUCI("f3g1", b)); // ply=5 (ply=1 repeats, i=4 < 5 -> STRICTLY inside tree!)
    CHECK(b.isRepetition(5), "2-fold strictly inside search tree must draw");

    // 4. 3-fold at root (ply=0) MUST draw
    b.reset();
    for (int rep = 0; rep < 2; ++rep) {
        b.applyMove(Move::fromUCI("g1f3", b));
        b.applyMove(Move::fromUCI("g8f6", b));
        b.applyMove(Move::fromUCI("f3g1", b));
        b.applyMove(Move::fromUCI("f6g8", b));
    }
    CHECK(b.isThreefoldRepetition(), "3-fold repetition at root must draw");

    // 5. 50-move rule checkmate precedence on halfmoveClock == 100
    b.loadFEN("7k/6Q1/6K1/8/8/8/8/8 b - - 100 60");
    Search::setTTSize(16);
    Search::clearTT();
    Search::SearchWorker w(0);
    w.board = b;
    w.limits.depth = 2;
    int qScore = w.quiescence(-Search::MATE_SCORE, Search::MATE_SCORE, 1);
    CHECK(qScore == -Search::MATE_SCORE + 1, "qsearch checkmate beats 50-move draw");
    int nScore = w.negamax(2, -Search::MATE_SCORE, Search::MATE_SCORE, 1, false, Move(), Move(), false);
    CHECK(nScore == -Search::MATE_SCORE + 1, "negamax checkmate beats 50-move draw");

    // 6. isPseudoLegal hardening edge cases
    b.loadFEN("4k3/4P3/8/8/8/8/8/4K3 w - - 0 1");
    Move noPromo(E7, E8, W_PAWN, NO_PIECE, NO_PIECE);
    CHECK(!Search::isPseudoLegal(b, noPromo), "pawn to rank 8 without promo rejected");
    Move badPromo(E1, E2, W_KING, NO_PIECE, W_QUEEN);
    CHECK(!Search::isPseudoLegal(b, badPromo), "king promotion rejected");
    Move wrongRankPromo(E2, E3, W_PAWN, NO_PIECE, W_QUEEN);
    b.loadFEN("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
    CHECK(!Search::isPseudoLegal(b, wrongRankPromo), "non-rank-8 promo rejected");

    // Bogus castling without rook
    b.loadFEN("4k3/8/8/8/8/8/8/4K3 w KQ - 0 1");
    Move noRookCastle(E1, G1, W_KING, NO_PIECE, NO_PIECE, true);
    CHECK(!Search::isPseudoLegal(b, noRookCastle), "castle without rook rejected");

    // Bogus castling from wrong square
    b.loadFEN("4k3/8/8/8/8/8/8/3K3R w K - 0 1");
    Move wrongFromCastle(D1, G1, W_KING, NO_PIECE, NO_PIECE, true);
    CHECK(!Search::isPseudoLegal(b, wrongFromCastle), "castle from non-E1 rejected");

    // Bogus EP flag onto occupied square
    b.loadFEN("4k3/8/5r2/4Pp2/8/8/8/4K3 w - f6 0 1");
    Move badEP(E5, F6, W_PAWN, B_PAWN, NO_PIECE, false, true);
    CHECK(!Search::isPseudoLegal(b, badEP), "EP onto occupied square rejected");

    PASS_TEST("repetition_fifty_move_and_pseudolegal");
}

int main() {
    Movegen::initAttackTables();
    Board::initZobrist();
    Evaluate::init();
    Search::setTTSize(16);
    ThreadPool::init(1);

    testIncrementalHashesAndGivesCheck();
    testTTAndMovePacking();
    testEvalColorFlipSymmetry();
    testPawnHashConsistency();
    testEvalTraceMatchesEvaluate();
    testEndgameScalingChecks();
    testSEEConsistency();
    testRepetitionAndFiftyMoveAndPseudoLegal();

    ThreadPool::cleanup();

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return (g_failed == 0) ? 0 : 1;
}
