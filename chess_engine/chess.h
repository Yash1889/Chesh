#ifndef CHESS_H
#define CHESS_H

#include <string>
#include <vector>
#include <cstdint>

enum PieceType {
    EMPTY = 0,
    PAWN = 1,
    ROOK = 2,
    KNIGHT = 3,
    BISHOP = 4,
    QUEEN = 5,
    KING = 6
};

enum Color {
    WHITE = 0,
    BLACK = 1
};

struct Position {
    int row;
    int col;
    
    Position(int r = -1, int c = -1) : row(r), col(c) {}
    bool isValid() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }
    bool operator==(const Position& other) const { return row == other.row && col == other.col; }
};

struct Move {
    Position from;
    Position to;
    PieceType promotion; // For pawn promotion
    bool isEnPassant;
    bool isCastling;
    bool isCapture;
    
    Move() : promotion(EMPTY), isEnPassant(false), isCastling(false), isCapture(false) {}
    Move(Position f, Position t) : from(f), to(t), promotion(EMPTY), isEnPassant(false), isCastling(false), isCapture(false) {}
};

class ChessBoard {
private:
    uint8_t board[8][8]; // Each cell: piece type (3 bits) + color (1 bit) = 4 bits
    Color currentTurn;
    bool whiteKingMoved;
    bool blackKingMoved;
    bool whiteRookKingMoved;   // Kingside rook
    bool whiteRookQueenMoved;  // Queenside rook
    bool blackRookKingMoved;
    bool blackRookQueenMoved;
    Position enPassantTarget; // Square where en passant capture is possible
    int halfMoveClock; // For 50-move rule
    int fullMoveNumber;
    
    // Helper functions
    Color getPieceColor(int row, int col) const;
    PieceType getPieceType(int row, int col) const;
    void setPiece(int row, int col, PieceType type, Color color);
    void clearPiece(int row, int col);
    bool isSquareAttacked(int row, int col, Color byColor) const;
    bool isValidMove(const Move& move);
    std::vector<Move> generateMovesForPiece(int row, int col) const;
    std::vector<Move> generatePawnMoves(int row, int col) const;
    std::vector<Move> generateRookMoves(int row, int col) const;
    std::vector<Move> generateBishopMoves(int row, int col) const;
    std::vector<Move> generateKnightMoves(int row, int col) const;
    std::vector<Move> generateQueenMoves(int row, int col) const;
    std::vector<Move> generateKingMoves(int row, int col) const;
    bool canCastle(bool kingside, Color color) const;
    void makeMoveInternal(const Move& move);
    void unmakeMoveInternal(const Move& move, uint8_t capturedPiece, Position oldEnPassant);
    
public:
    ChessBoard();
    void reset();
    
    // Game state queries
    bool isInCheck(Color color) const;
    bool isInCheckmate(Color color);
    bool isInStalemate(Color color);
    bool isGameOver();
    Color getCurrentTurn() const { return currentTurn; }
    
    // Move execution
    bool makeMove(const Move& move);
    bool makeMove(const std::string& moveStr); // UCI format like "e2e4"
    std::vector<Move> getLegalMoves();
    std::vector<Move> getLegalMovesForSquare(int row, int col);
    
    // Board state
    std::string getFEN() const;
    void loadFEN(const std::string& fen);
    std::string getBoardString() const; // For debugging
    
    // Export for web interface
    std::string getBoardJSON() const;
    std::string getGameStateJSON();
};

// C interface for Python binding
extern "C" {
    ChessBoard* chess_create();
    void chess_destroy(ChessBoard* board);
    void chess_reset(ChessBoard* board);
    int chess_make_move(ChessBoard* board, const char* moveStr);
    char* chess_get_board_json(ChessBoard* board);
    char* chess_get_game_state_json(ChessBoard* board);
    char* chess_get_legal_moves_json(ChessBoard* board);
    char* chess_get_legal_moves_for_square_json(ChessBoard* board, int row, int col);
}

#endif // CHESS_H
