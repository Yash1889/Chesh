#include "chess.h"
#include <cstring>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cmath>

// Helper macros
#define GET_PIECE_TYPE(cell) ((PieceType)((cell) & 0x07))
#define GET_PIECE_COLOR(cell) ((Color)(((cell) >> 3) & 0x01))
#define SET_PIECE(cell, type, color) ((cell) = (type) | ((color) << 3))

ChessBoard::ChessBoard() {
    reset();
}

void ChessBoard::reset() {
    // Initialize empty board
    memset(board, 0, sizeof(board));
    
    // Set up initial position
    // Black pieces (top)
    setPiece(0, 0, ROOK, BLACK);
    setPiece(0, 1, KNIGHT, BLACK);
    setPiece(0, 2, BISHOP, BLACK);
    setPiece(0, 3, QUEEN, BLACK);
    setPiece(0, 4, KING, BLACK);
    setPiece(0, 5, BISHOP, BLACK);
    setPiece(0, 6, KNIGHT, BLACK);
    setPiece(0, 7, ROOK, BLACK);
    for (int i = 0; i < 8; i++) {
        setPiece(1, i, PAWN, BLACK);
    }
    
    // White pieces (bottom)
    for (int i = 0; i < 8; i++) {
        setPiece(6, i, PAWN, WHITE);
    }
    setPiece(7, 0, ROOK, WHITE);
    setPiece(7, 1, KNIGHT, WHITE);
    setPiece(7, 2, BISHOP, WHITE);
    setPiece(7, 3, QUEEN, WHITE);
    setPiece(7, 4, KING, WHITE);
    setPiece(7, 5, BISHOP, WHITE);
    setPiece(7, 6, KNIGHT, WHITE);
    setPiece(7, 7, ROOK, WHITE);
    
    currentTurn = WHITE;
    whiteKingMoved = false;
    blackKingMoved = false;
    whiteRookKingMoved = false;
    whiteRookQueenMoved = false;
    blackRookKingMoved = false;
    blackRookQueenMoved = false;
    enPassantTarget = Position(-1, -1);
    halfMoveClock = 0;
    fullMoveNumber = 1;
}

Color ChessBoard::getPieceColor(int row, int col) const {
    if (row < 0 || row >= 8 || col < 0 || col >= 8) return WHITE;
    return GET_PIECE_COLOR(board[row][col]);
}

PieceType ChessBoard::getPieceType(int row, int col) const {
    if (row < 0 || row >= 8 || col < 0 || col >= 8) return EMPTY;
    return GET_PIECE_TYPE(board[row][col]);
}

void ChessBoard::setPiece(int row, int col, PieceType type, Color color) {
    if (row >= 0 && row < 8 && col >= 0 && col < 8) {
        SET_PIECE(board[row][col], type, color);
    }
}

void ChessBoard::clearPiece(int row, int col) {
    if (row >= 0 && row < 8 && col >= 0 && col < 8) {
        board[row][col] = 0;
    }
}

bool ChessBoard::isSquareAttacked(int row, int col, Color byColor) const {
    // Check pawn attacks
    int pawnDir = (byColor == WHITE) ? -1 : 1;
    if (row + pawnDir >= 0 && row + pawnDir < 8) {
        if (col - 1 >= 0 && getPieceType(row + pawnDir, col - 1) == PAWN && 
            getPieceColor(row + pawnDir, col - 1) == byColor) {
            return true;
        }
        if (col + 1 < 8 && getPieceType(row + pawnDir, col + 1) == PAWN && 
            getPieceColor(row + pawnDir, col + 1) == byColor) {
            return true;
        }
    }
    
    // Check knight attacks
    int knightMoves[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
    for (int i = 0; i < 8; i++) {
        int nr = row + knightMoves[i][0];
        int nc = col + knightMoves[i][1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            if (getPieceType(nr, nc) == KNIGHT && getPieceColor(nr, nc) == byColor) {
                return true;
            }
        }
    }
    
    // Check rook/queen attacks (horizontal and vertical)
    int rookDirs[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
    for (int d = 0; d < 4; d++) {
        for (int step = 1; step < 8; step++) {
            int nr = row + rookDirs[d][0] * step;
            int nc = col + rookDirs[d][1] * step;
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            PieceType pt = getPieceType(nr, nc);
            if (pt != EMPTY) {
                if (getPieceColor(nr, nc) == byColor && (pt == ROOK || pt == QUEEN)) {
                    return true;
                }
                break;
            }
        }
    }
    
    // Check bishop/queen attacks (diagonal)
    int bishopDirs[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    for (int d = 0; d < 4; d++) {
        for (int step = 1; step < 8; step++) {
            int nr = row + bishopDirs[d][0] * step;
            int nc = col + bishopDirs[d][1] * step;
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            PieceType pt = getPieceType(nr, nc);
            if (pt != EMPTY) {
                if (getPieceColor(nr, nc) == byColor && (pt == BISHOP || pt == QUEEN)) {
                    return true;
                }
                break;
            }
        }
    }
    
    // Check king attacks
    int kingMoves[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    for (int i = 0; i < 8; i++) {
        int nr = row + kingMoves[i][0];
        int nc = col + kingMoves[i][1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            if (getPieceType(nr, nc) == KING && getPieceColor(nr, nc) == byColor) {
                return true;
            }
        }
    }
    
    return false;
}

bool ChessBoard::isInCheck(Color color) const {
    // Find the king
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (getPieceType(r, c) == KING && getPieceColor(r, c) == color) {
                return isSquareAttacked(r, c, (color == WHITE) ? BLACK : WHITE);
            }
        }
    }
    return false;
}

std::vector<Move> ChessBoard::generatePawnMoves(int row, int col) const {
    std::vector<Move> moves;
    Color color = getPieceColor(row, col);
    int direction = (color == WHITE) ? -1 : 1;
    int startRow = (color == WHITE) ? 6 : 1;
    
    // Move forward one square
    if (row + direction >= 0 && row + direction < 8) {
        if (getPieceType(row + direction, col) == EMPTY) {
            Move m(Position(row, col), Position(row + direction, col));
            if (row + direction == 0 || row + direction == 7) {
                // Promotion - add all promotion options
                for (PieceType promo : {QUEEN, ROOK, BISHOP, KNIGHT}) {
                    m.promotion = promo;
                    moves.push_back(m);
                }
            } else {
                moves.push_back(m);
            }
            
            // Move forward two squares from starting position
            if (row == startRow && getPieceType(row + 2*direction, col) == EMPTY) {
                moves.push_back(Move(Position(row, col), Position(row + 2*direction, col)));
            }
        }
        
        // Capture diagonally
        for (int dc : {-1, 1}) {
            int nc = col + dc;
            if (nc >= 0 && nc < 8) {
                PieceType pt = getPieceType(row + direction, nc);
                if (pt != EMPTY && getPieceColor(row + direction, nc) != color) {
                    Move m(Position(row, col), Position(row + direction, nc));
                    m.isCapture = true;
                    // Edge case: Promotion on capture too
                    if (row + direction == 0 || row + direction == 7) {
                        for (PieceType promo : {QUEEN, ROOK, BISHOP, KNIGHT}) {
                            m.promotion = promo;
                            moves.push_back(m);
                        }
                    } else {
                        moves.push_back(m);
                    }
                }
            }
        }
        
        // En passant
        if (enPassantTarget.isValid()) {
            // Edge case: En passant can only happen on specific ranks
            // White pawns on 5th rank (row 3) can capture en passant to 6th rank (row 2)
            // Black pawns on 4th rank (row 4) can capture en passant to 3rd rank (row 5)
            bool canCaptureEP = false;
            if (color == WHITE && row == 3) {
                // White pawn on 5th rank, en passant target should be on 6th rank (row 2)
                canCaptureEP = (enPassantTarget.row == 2 && 
                               (col - 1 == enPassantTarget.col || col + 1 == enPassantTarget.col));
            } else if (color == BLACK && row == 4) {
                // Black pawn on 4th rank, en passant target should be on 3rd rank (row 5)
                canCaptureEP = (enPassantTarget.row == 5 && 
                               (col - 1 == enPassantTarget.col || col + 1 == enPassantTarget.col));
            }
            
            if (canCaptureEP) {
                Move m(Position(row, col), enPassantTarget);
                m.isEnPassant = true;
                m.isCapture = true;
                moves.push_back(m);
            }
        }
    }
    
    return moves;
}

std::vector<Move> ChessBoard::generateRookMoves(int row, int col) const {
    std::vector<Move> moves;
    Color color = getPieceColor(row, col);
    int dirs[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
    
    for (int d = 0; d < 4; d++) {
        for (int step = 1; step < 8; step++) {
            int nr = row + dirs[d][0] * step;
            int nc = col + dirs[d][1] * step;
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            
            PieceType pt = getPieceType(nr, nc);
            if (pt == EMPTY) {
                moves.push_back(Move(Position(row, col), Position(nr, nc)));
            } else {
                if (getPieceColor(nr, nc) != color) {
                    Move m(Position(row, col), Position(nr, nc));
                    m.isCapture = true;
                    moves.push_back(m);
                }
                break;
            }
        }
    }
    
    return moves;
}

std::vector<Move> ChessBoard::generateBishopMoves(int row, int col) const {
    std::vector<Move> moves;
    Color color = getPieceColor(row, col);
    int dirs[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
    
    for (int d = 0; d < 4; d++) {
        for (int step = 1; step < 8; step++) {
            int nr = row + dirs[d][0] * step;
            int nc = col + dirs[d][1] * step;
            if (nr < 0 || nr >= 8 || nc < 0 || nc >= 8) break;
            
            PieceType pt = getPieceType(nr, nc);
            if (pt == EMPTY) {
                moves.push_back(Move(Position(row, col), Position(nr, nc)));
            } else {
                if (getPieceColor(nr, nc) != color) {
                    Move m(Position(row, col), Position(nr, nc));
                    m.isCapture = true;
                    moves.push_back(m);
                }
                break;
            }
        }
    }
    
    return moves;
}

std::vector<Move> ChessBoard::generateKnightMoves(int row, int col) const {
    std::vector<Move> moves;
    Color color = getPieceColor(row, col);
    int knightMoves[8][2] = {{-2,-1}, {-2,1}, {-1,-2}, {-1,2}, {1,-2}, {1,2}, {2,-1}, {2,1}};
    
    for (int i = 0; i < 8; i++) {
        int nr = row + knightMoves[i][0];
        int nc = col + knightMoves[i][1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            PieceType pt = getPieceType(nr, nc);
            if (pt == EMPTY || getPieceColor(nr, nc) != color) {
                Move m(Position(row, col), Position(nr, nc));
                if (pt != EMPTY) m.isCapture = true;
                moves.push_back(m);
            }
        }
    }
    
    return moves;
}

std::vector<Move> ChessBoard::generateQueenMoves(int row, int col) const {
    std::vector<Move> moves;
    // Queen moves like both rook and bishop
    std::vector<Move> rookMoves = generateRookMoves(row, col);
    std::vector<Move> bishopMoves = generateBishopMoves(row, col);
    moves.insert(moves.end(), rookMoves.begin(), rookMoves.end());
    moves.insert(moves.end(), bishopMoves.begin(), bishopMoves.end());
    return moves;
}

bool ChessBoard::canCastle(bool kingside, Color color) const {
    // Edge case 1: Cannot castle if king is in check
    if (isInCheck(color)) return false;
    
    if (color == WHITE) {
        if (whiteKingMoved) return false;
        if (kingside && whiteRookKingMoved) return false;
        if (!kingside && whiteRookQueenMoved) return false;
        
        int row = 7;
        int kingCol = 4;
        
        // Edge case 2: Verify rook is actually on the starting square
        if (kingside) {
            if (getPieceType(row, 7) != ROOK || getPieceColor(row, 7) != WHITE) return false;
            // Check if squares between king and rook are empty and not attacked
            if (getPieceType(row, 5) != EMPTY || getPieceType(row, 6) != EMPTY) return false;
            // Edge case 3: King cannot castle through check or into check
            if (isSquareAttacked(row, kingCol, BLACK) || isSquareAttacked(row, 5, BLACK) || 
                isSquareAttacked(row, 6, BLACK)) return false;
        } else {
            if (getPieceType(row, 0) != ROOK || getPieceColor(row, 0) != WHITE) return false;
            if (getPieceType(row, 1) != EMPTY || getPieceType(row, 2) != EMPTY || 
                getPieceType(row, 3) != EMPTY) return false;
            if (isSquareAttacked(row, kingCol, BLACK) || isSquareAttacked(row, 3, BLACK) || 
                isSquareAttacked(row, 2, BLACK)) return false;
        }
    } else {
        if (blackKingMoved) return false;
        if (kingside && blackRookKingMoved) return false;
        if (!kingside && blackRookQueenMoved) return false;
        
        int row = 0;
        int kingCol = 4;
        
        // Edge case 2: Verify rook is actually on the starting square
        if (kingside) {
            if (getPieceType(row, 7) != ROOK || getPieceColor(row, 7) != BLACK) return false;
            if (getPieceType(row, 5) != EMPTY || getPieceType(row, 6) != EMPTY) return false;
            // Edge case 3: King cannot castle through check or into check
            if (isSquareAttacked(row, kingCol, WHITE) || isSquareAttacked(row, 5, WHITE) || 
                isSquareAttacked(row, 6, WHITE)) return false;
        } else {
            if (getPieceType(row, 0) != ROOK || getPieceColor(row, 0) != BLACK) return false;
            if (getPieceType(row, 1) != EMPTY || getPieceType(row, 2) != EMPTY || 
                getPieceType(row, 3) != EMPTY) return false;
            if (isSquareAttacked(row, kingCol, WHITE) || isSquareAttacked(row, 3, WHITE) || 
                isSquareAttacked(row, 2, WHITE)) return false;
        }
    }
    return true;
}

std::vector<Move> ChessBoard::generateKingMoves(int row, int col) const {
    std::vector<Move> moves;
    Color color = getPieceColor(row, col);
    int kingMoves[8][2] = {{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}};
    
    for (int i = 0; i < 8; i++) {
        int nr = row + kingMoves[i][0];
        int nc = col + kingMoves[i][1];
        if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
            PieceType pt = getPieceType(nr, nc);
            if (pt == EMPTY || getPieceColor(nr, nc) != color) {
                Move m(Position(row, col), Position(nr, nc));
                if (pt != EMPTY) m.isCapture = true;
                moves.push_back(m);
            }
        }
    }
    
    // Castling - Edge case: Only generate if king is on starting square and it's the correct turn
    if (color == WHITE && row == 7 && col == 4 && currentTurn == WHITE) {
        if (canCastle(true, WHITE)) {
            Move m(Position(7, 4), Position(7, 6));
            m.isCastling = true;
            moves.push_back(m);
        }
        if (canCastle(false, WHITE)) {
            Move m(Position(7, 4), Position(7, 2));
            m.isCastling = true;
            moves.push_back(m);
        }
    } else if (color == BLACK && row == 0 && col == 4 && currentTurn == BLACK) {
        if (canCastle(true, BLACK)) {
            Move m(Position(0, 4), Position(0, 6));
            m.isCastling = true;
            moves.push_back(m);
        }
        if (canCastle(false, BLACK)) {
            Move m(Position(0, 4), Position(0, 2));
            m.isCastling = true;
            moves.push_back(m);
        }
    }
    
    return moves;
}

std::vector<Move> ChessBoard::generateMovesForPiece(int row, int col) const {
    // Edge case: Validate square is on board
    if (row < 0 || row >= 8 || col < 0 || col >= 8) {
        return std::vector<Move>();
    }
    
    PieceType type = getPieceType(row, col);
    Color color = getPieceColor(row, col);
    
    // Edge case: No piece on square or wrong color
    if (type == EMPTY || color != currentTurn) {
        return std::vector<Move>();
    }
    
    switch (type) {
        case PAWN: return generatePawnMoves(row, col);
        case ROOK: return generateRookMoves(row, col);
        case BISHOP: return generateBishopMoves(row, col);
        case KNIGHT: return generateKnightMoves(row, col);
        case QUEEN: return generateQueenMoves(row, col);
        case KING: return generateKingMoves(row, col);
        default: return std::vector<Move>();
    }
}

bool ChessBoard::isValidMove(const Move& move) {
    // Check if move is in legal moves list
    std::vector<Move> legalMoves = getLegalMoves();
    for (const Move& m : legalMoves) {
        if (m.from.row == move.from.row && m.from.col == move.from.col &&
            m.to.row == move.to.row && m.to.col == move.to.col &&
            m.promotion == move.promotion) {
            return true;
        }
    }
    return false;
}

std::vector<Move> ChessBoard::getLegalMoves() {
    std::vector<Move> allMoves;
    
    // Generate all possible moves
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (getPieceColor(r, c) == currentTurn) {
                std::vector<Move> pieceMoves = generateMovesForPiece(r, c);
                allMoves.insert(allMoves.end(), pieceMoves.begin(), pieceMoves.end());
            }
        }
    }
    
    // Filter out moves that leave own king in check
    std::vector<Move> legalMoves;
    Color originalTurn = currentTurn;
    for (const Move& move : allMoves) {
        // Save state
        uint8_t capturedPiece = board[move.to.row][move.to.col];
        Position oldEnPassant = enPassantTarget;
        bool oldWhiteKingMoved = whiteKingMoved;
        bool oldBlackKingMoved = blackKingMoved;
        bool oldWhiteRookKingMoved = whiteRookKingMoved;
        bool oldWhiteRookQueenMoved = whiteRookQueenMoved;
        bool oldBlackRookKingMoved = blackRookKingMoved;
        bool oldBlackRookQueenMoved = blackRookQueenMoved;
        Color movedColor = originalTurn; // Save the color of the piece being moved
        
        // Make the move temporarily
        makeMoveInternal(move);
        
        // Check if the king of the color that just moved is in check
        // (after makeMoveInternal, currentTurn has changed to the opponent)
        bool inCheck = isInCheck(movedColor);
        
        // Unmake the move
        unmakeMoveInternal(move, capturedPiece, oldEnPassant);
        
        // Restore castling rights (simplified - in production, store full state)
        whiteKingMoved = oldWhiteKingMoved;
        blackKingMoved = oldBlackKingMoved;
        whiteRookKingMoved = oldWhiteRookKingMoved;
        whiteRookQueenMoved = oldWhiteRookQueenMoved;
        blackRookKingMoved = oldBlackRookKingMoved;
        blackRookQueenMoved = oldBlackRookQueenMoved;
        currentTurn = originalTurn;
        
        if (!inCheck) {
            legalMoves.push_back(move);
        }
    }
    
    return legalMoves;
}

std::vector<Move> ChessBoard::getLegalMovesForSquare(int row, int col) {
    std::vector<Move> allMoves = getLegalMoves();
    std::vector<Move> filtered;
    
    for (const Move& m : allMoves) {
        if (m.from.row == row && m.from.col == col) {
            filtered.push_back(m);
        }
    }
    
    return filtered;
}

void ChessBoard::makeMoveInternal(const Move& move) {
    PieceType pieceType = getPieceType(move.from.row, move.from.col);
    Color pieceColor = getPieceColor(move.from.row, move.from.col);
    
    // Check if capturing a rook (affects castling rights) - must check BEFORE moving
    if (!move.isEnPassant) {
        PieceType capturedType = getPieceType(move.to.row, move.to.col);
        if (capturedType == ROOK) {
            Color capturedColor = getPieceColor(move.to.row, move.to.col);
            if (capturedColor == WHITE) {
                if (move.to.row == 7 && move.to.col == 7) whiteRookKingMoved = true;
                if (move.to.row == 7 && move.to.col == 0) whiteRookQueenMoved = true;
            } else {
                if (move.to.row == 0 && move.to.col == 7) blackRookKingMoved = true;
                if (move.to.row == 0 && move.to.col == 0) blackRookQueenMoved = true;
            }
        }
    }
    
    // Handle en passant
    if (move.isEnPassant) {
        // The captured pawn is on the same row as the capturing pawn, same file as the target
        // For white: capturing pawn moves from row 3 to row 2, captured pawn is on row 3
        // For black: capturing pawn moves from row 4 to row 5, captured pawn is on row 4
        int capturedPawnRow = move.from.row; // Same row as the capturing pawn started from
        clearPiece(capturedPawnRow, move.to.col);
    }
    
    // Handle castling
    if (move.isCastling) {
        if (move.to.col == 6) { // Kingside
            if (pieceColor == WHITE) {
                setPiece(7, 5, ROOK, WHITE);
                clearPiece(7, 7);
            } else {
                setPiece(0, 5, ROOK, BLACK);
                clearPiece(0, 7);
            }
        } else if (move.to.col == 2) { // Queenside
            if (pieceColor == WHITE) {
                setPiece(7, 3, ROOK, WHITE);
                clearPiece(7, 0);
            } else {
                setPiece(0, 3, ROOK, BLACK);
                clearPiece(0, 0);
            }
        }
    }
    
    // Move the piece
    if (move.promotion != EMPTY) {
        setPiece(move.to.row, move.to.col, move.promotion, pieceColor);
    } else {
        setPiece(move.to.row, move.to.col, pieceType, pieceColor);
    }
    clearPiece(move.from.row, move.from.col);
    
    // Update castling rights
    if (pieceType == KING) {
        if (pieceColor == WHITE) whiteKingMoved = true;
        else blackKingMoved = true;
    }
    if (pieceType == ROOK) {
        if (pieceColor == WHITE) {
            if (move.from.row == 7 && move.from.col == 7) whiteRookKingMoved = true;
            if (move.from.row == 7 && move.from.col == 0) whiteRookQueenMoved = true;
        } else {
            if (move.from.row == 0 && move.from.col == 7) blackRookKingMoved = true;
            if (move.from.row == 0 && move.from.col == 0) blackRookQueenMoved = true;
        }
    }
    
    // Update en passant target
    enPassantTarget = Position(-1, -1);
    if (pieceType == PAWN && abs(move.to.row - move.from.row) == 2) {
        // En passant target is the square the pawn "jumped over"
        // For white: from row 6 to row 4, target is row 5
        // For black: from row 1 to row 3, target is row 2
        int epRow = (pieceColor == WHITE) ? move.to.row + 1 : move.to.row - 1;
        enPassantTarget = Position(epRow, move.to.col);
    }
    
    // Update move counters
    if (pieceType == PAWN || move.isCapture) {
        halfMoveClock = 0;
    } else {
        halfMoveClock++;
    }
    
    if (currentTurn == BLACK) {
        fullMoveNumber++;
    }
    
    currentTurn = (currentTurn == WHITE) ? BLACK : WHITE;
}

void ChessBoard::unmakeMoveInternal(const Move& move, uint8_t capturedPiece, Position oldEnPassant) {
    // Reverse the turn first
    Color pieceColor = (currentTurn == WHITE) ? BLACK : WHITE;
    
    // Restore the piece to its original position
    PieceType pieceType = getPieceType(move.to.row, move.to.col);
    if (move.promotion != EMPTY) {
        pieceType = PAWN; // It was a pawn before promotion
    }
    setPiece(move.from.row, move.from.col, pieceType, pieceColor);
    
    // Restore captured piece or clear square
    if (move.isEnPassant) {
        // Restore captured pawn (on the same row as the capturing pawn started from)
        int capturedPawnRow = move.from.row;
        setPiece(capturedPawnRow, move.to.col, PAWN, (pieceColor == WHITE) ? BLACK : WHITE);
        clearPiece(move.to.row, move.to.col);
    } else if (move.isCastling) {
        // Restore rook
        if (move.to.col == 6) { // Kingside
            if (pieceColor == WHITE) {
                setPiece(7, 7, ROOK, WHITE);
                clearPiece(7, 5);
            } else {
                setPiece(0, 7, ROOK, BLACK);
                clearPiece(0, 5);
            }
        } else { // Queenside
            if (pieceColor == WHITE) {
                setPiece(7, 0, ROOK, WHITE);
                clearPiece(7, 3);
            } else {
                setPiece(0, 0, ROOK, BLACK);
                clearPiece(0, 3);
            }
        }
        clearPiece(move.to.row, move.to.col);
    } else {
        // Restore captured piece or clear
        if (capturedPiece != 0) {
            board[move.to.row][move.to.col] = capturedPiece;
        } else {
            clearPiece(move.to.row, move.to.col);
        }
    }
    
    // Restore en passant
    enPassantTarget = oldEnPassant;
    
    // Restore turn
    currentTurn = pieceColor;
    
    // Note: Castling rights and move counters are not fully restored in this simplified version
    // For a production engine, you'd want to store and restore all state
}

bool ChessBoard::makeMove(const Move& move) {
    if (!isValidMove(move)) {
        return false;
    }
    
    makeMoveInternal(move);
    return true;
}

bool ChessBoard::makeMove(const std::string& moveStr) {
    // Edge case: Validate move string format
    if (moveStr.length() < 4) return false;
    
    int fromCol = moveStr[0] - 'a';
    int fromRow = 8 - (moveStr[1] - '0');
    int toCol = moveStr[2] - 'a';
    int toRow = 8 - (moveStr[3] - '0');
    
    // Edge case: Validate coordinates are within bounds
    if (fromCol < 0 || fromCol >= 8 || fromRow < 0 || fromRow >= 8 ||
        toCol < 0 || toCol >= 8 || toRow < 0 || toRow >= 8) {
        return false;
    }
    
    // Edge case: Cannot move from same square to same square
    if (fromRow == toRow && fromCol == toCol) return false;
    
    // Edge case: Verify there's a piece on the source square
    PieceType sourcePiece = getPieceType(fromRow, fromCol);
    if (sourcePiece == EMPTY) return false;
    
    // Edge case: Verify it's the correct player's turn
    if (getPieceColor(fromRow, fromCol) != currentTurn) return false;
    
    Move move(Position(fromRow, fromCol), Position(toRow, toCol));
    
    // Edge case: Handle promotion - only valid on 8th/1st rank
    if (moveStr.length() >= 5) {
        char promo = moveStr[4];
        // Edge case: Promotion only valid if moving to promotion rank
        if (toRow == 0 || toRow == 7) {
            switch (promo) {
                case 'q': move.promotion = QUEEN; break;
                case 'r': move.promotion = ROOK; break;
                case 'b': move.promotion = BISHOP; break;
                case 'n': move.promotion = KNIGHT; break;
                default: move.promotion = QUEEN; break;
            }
        } else {
            // Invalid promotion - not on promotion rank
            return false;
        }
    } else {
        // Edge case: If pawn reaches promotion rank, promotion is mandatory
        if (sourcePiece == PAWN && (toRow == 0 || toRow == 7)) {
            // Default to queen if no promotion specified
            move.promotion = QUEEN;
        }
    }
    
    return makeMove(move);
}

bool ChessBoard::isInCheckmate(Color color) {
    if (!isInCheck(color)) return false;
    std::vector<Move> legalMoves = getLegalMoves();
    return legalMoves.empty();
}

bool ChessBoard::isInStalemate(Color color) {
    if (isInCheck(color)) return false;
    std::vector<Move> legalMoves = getLegalMoves();
    return legalMoves.empty();
}

bool ChessBoard::isGameOver() {
    return isInCheckmate(currentTurn) || isInStalemate(currentTurn);
}

std::string ChessBoard::getBoardJSON() const {
    std::ostringstream oss;
    oss << "[";
    for (int r = 0; r < 8; r++) {
        oss << "[";
        for (int c = 0; c < 8; c++) {
            PieceType type = getPieceType(r, c);
            Color color = getPieceColor(r, c);
            if (type == EMPTY) {
                oss << "null";
            } else {
                oss << "{";
                oss << "\"type\":" << (int)type << ",";
                oss << "\"color\":" << (int)color;
                oss << "}";
            }
            if (c < 7) oss << ",";
        }
        oss << "]";
        if (r < 7) oss << ",";
    }
    oss << "]";
    return oss.str();
}

std::string ChessBoard::getGameStateJSON() {
    std::ostringstream oss;
    oss << "{";
    oss << "\"currentTurn\":" << (int)currentTurn << ",";
    oss << "\"inCheck\":" << (isInCheck(currentTurn) ? "true" : "false") << ",";
    oss << "\"inCheckmate\":" << (isInCheckmate(currentTurn) ? "true" : "false") << ",";
    oss << "\"inStalemate\":" << (isInStalemate(currentTurn) ? "true" : "false") << ",";
    oss << "\"gameOver\":" << (isGameOver() ? "true" : "false");
    oss << "}";
    return oss.str();
}

std::string ChessBoard::getFEN() const {
    // Simplified FEN - full implementation would include all fields
    std::ostringstream fen;
    for (int r = 0; r < 8; r++) {
        int emptyCount = 0;
        for (int c = 0; c < 8; c++) {
            PieceType type = getPieceType(r, c);
            if (type == EMPTY) {
                emptyCount++;
            } else {
                if (emptyCount > 0) {
                    fen << emptyCount;
                    emptyCount = 0;
                }
                Color color = getPieceColor(r, c);
                char piece = ' ';
                switch (type) {
                    case PAWN: piece = 'p'; break;
                    case ROOK: piece = 'r'; break;
                    case KNIGHT: piece = 'n'; break;
                    case BISHOP: piece = 'b'; break;
                    case QUEEN: piece = 'q'; break;
                    case KING: piece = 'k'; break;
                    default: break;
                }
                if (color == WHITE) piece = toupper(piece);
                fen << piece;
            }
        }
        if (emptyCount > 0) fen << emptyCount;
        if (r < 7) fen << "/";
    }
    fen << " " << (currentTurn == WHITE ? "w" : "b");
    return fen.str();
}

void ChessBoard::loadFEN(const std::string& fen) {
    // Implementation for loading FEN - simplified for now
    (void)fen; // Suppress unused parameter warning
    reset();
}

std::string ChessBoard::getBoardString() const {
    std::string result = "  a b c d e f g h\n";
    for (int r = 0; r < 8; r++) {
        result += std::to_string(8 - r) + " ";
        for (int c = 0; c < 8; c++) {
            PieceType type = getPieceType(r, c);
            if (type == EMPTY) {
                result += ". ";
            } else {
                Color color = getPieceColor(r, c);
                char piece = ' ';
                switch (type) {
                    case PAWN: piece = 'P'; break;
                    case ROOK: piece = 'R'; break;
                    case KNIGHT: piece = 'N'; break;
                    case BISHOP: piece = 'B'; break;
                    case QUEEN: piece = 'Q'; break;
                    case KING: piece = 'K'; break;
                    default: break;
                }
                if (color == BLACK) piece = tolower(piece);
                result += piece;
                result += " ";
            }
        }
        result += "\n";
    }
    return result;
}

// C interface implementation
extern "C" {
    ChessBoard* chess_create() {
        return new ChessBoard();
    }
    
    void chess_destroy(ChessBoard* board) {
        delete board;
    }
    
    void chess_reset(ChessBoard* board) {
        board->reset();
    }
    
    int chess_make_move(ChessBoard* board, const char* moveStr) {
        return board->makeMove(moveStr) ? 1 : 0;
    }
    
    char* chess_get_board_json(ChessBoard* board) {
        std::string json = board->getBoardJSON();
        char* result = (char*)malloc(json.length() + 1);
        strcpy(result, json.c_str());
        return result;
    }
    
    char* chess_get_game_state_json(ChessBoard* board) {
        std::string json = board->getGameStateJSON();
        char* result = (char*)malloc(json.length() + 1);
        strcpy(result, json.c_str());
        return result;
    }
    
    char* chess_get_legal_moves_json(ChessBoard* board) {
        std::vector<Move> moves = board->getLegalMoves();
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < moves.size(); i++) {
            oss << "{";
            oss << "\"from\":{\"row\":" << moves[i].from.row << ",\"col\":" << moves[i].from.col << "},";
            oss << "\"to\":{\"row\":" << moves[i].to.row << ",\"col\":" << moves[i].to.col << "},";
            oss << "\"promotion\":" << (int)moves[i].promotion;
            oss << "}";
            if (i < moves.size() - 1) oss << ",";
        }
        oss << "]";
        std::string json = oss.str();
        char* result = (char*)malloc(json.length() + 1);
        strcpy(result, json.c_str());
        return result;
    }
    
    char* chess_get_legal_moves_for_square_json(ChessBoard* board, int row, int col) {
        std::vector<Move> moves = board->getLegalMovesForSquare(row, col);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < moves.size(); i++) {
            oss << "{";
            oss << "\"from\":{\"row\":" << moves[i].from.row << ",\"col\":" << moves[i].from.col << "},";
            oss << "\"to\":{\"row\":" << moves[i].to.row << ",\"col\":" << moves[i].to.col << "},";
            oss << "\"promotion\":" << (int)moves[i].promotion;
            oss << "}";
            if (i < moves.size() - 1) oss << ",";
        }
        oss << "]";
        std::string json = oss.str();
        char* result = (char*)malloc(json.length() + 1);
        strcpy(result, json.c_str());
        return result;
    }
}
