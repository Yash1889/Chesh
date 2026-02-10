// Chess game client
const API_BASE = 'http://localhost:5000/api';
const GAME_ID = 'default';

let selectedSquare = null;
let boardState = null;
let currentTurn = 0; // 0 = white, 1 = black
let pendingPromotion = null;

const PIECE_SYMBOLS = {
    1: { 0: '♙', 1: '♟' }, // PAWN
    2: { 0: '♖', 1: '♜' }, // ROOK
    3: { 0: '♘', 1: '♞' }, // KNIGHT
    4: { 0: '♗', 1: '♝' }, // BISHOP
    5: { 0: '♕', 1: '♛' }, // QUEEN
    6: { 0: '♔', 1: '♚' }  // KING
};

// Initialize game
async function initGame() {
    await newGame();
    await updateBoard();
}

// Create new game
async function newGame() {
    try {
        const response = await fetch(`${API_BASE}/new_game`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ game_id: GAME_ID })
        });
        const data = await response.json();
        selectedSquare = null;
        pendingPromotion = null;
        return data;
    } catch (error) {
        console.error('Error creating new game:', error);
    }
}

// Update board display
async function updateBoard() {
    try {
        const response = await fetch(`${API_BASE}/board?game_id=${GAME_ID}`);
        const data = await response.json();
        boardState = data.board;
        currentTurn = data.gameState.currentTurn;
        
        renderBoard();
        updateStatus(data.gameState);
    } catch (error) {
        console.error('Error updating board:', error);
    }
}

// Render the chess board
function renderBoard() {
    const board = document.getElementById('board');
    board.innerHTML = '';
    
    for (let row = 0; row < 8; row++) {
        for (let col = 0; col < 8; col++) {
            const square = document.createElement('div');
            // Classic chess board: bottom-left (row 7, col 0) is light
            // So: (row + col) % 2 === 1 means light for white's perspective
            square.className = `square ${(row + col) % 2 === 1 ? 'light' : 'dark'}`;
            square.dataset.row = row;
            square.dataset.col = col;
            
            const piece = boardState[row][col];
            if (piece) {
                const pieceSymbol = PIECE_SYMBOLS[piece.type][piece.color];
                const pieceElement = document.createElement('div');
                pieceElement.className = 'piece';
                pieceElement.textContent = pieceSymbol;
                square.appendChild(pieceElement);
            }
            
            // Highlight selected square
            if (selectedSquare && selectedSquare.row === row && selectedSquare.col === col) {
                square.classList.add('selected');
            }
            
            square.addEventListener('click', () => handleSquareClick(row, col));
            board.appendChild(square);
        }
    }
    
    // Highlight possible moves if square is selected
    if (selectedSquare) {
        highlightPossibleMoves();
    }
    
    // Highlight king in check
    highlightKingInCheck();
}

// Highlight king in check
async function highlightKingInCheck() {
    try {
        const response = await fetch(`${API_BASE}/board?game_id=${GAME_ID}`);
        const data = await response.json();
        
        if (data.gameState.inCheck) {
            // Find the king
            for (let row = 0; row < 8; row++) {
                for (let col = 0; col < 8; col++) {
                    const piece = boardState[row][col];
                    if (piece && piece.type === 6 && piece.color === currentTurn) {
                        const square = document.querySelector(
                            `.square[data-row="${row}"][data-col="${col}"]`
                        );
                        if (square) {
                            square.classList.add('in-check');
                        }
                    }
                }
            }
        }
    } catch (error) {
        console.error('Error checking for check:', error);
    }
}

// Handle square click
async function handleSquareClick(row, col) {
    const piece = boardState[row][col];
    
    // If clicking on a piece of current turn, select it
    if (piece && piece.color === currentTurn) {
        selectedSquare = { row, col };
        await highlightPossibleMoves();
        renderBoard();
        return;
    }
    
    // If a square is selected, try to make a move
    if (selectedSquare) {
        const moveStr = formatMove(selectedSquare.row, selectedSquare.col, row, col);
        const success = await makeMove(moveStr, row, col);
        if (success) {
            selectedSquare = null;
        }
    }
}

// Format move string (e.g., "e2e4")
function formatMove(fromRow, fromCol, toRow, toCol) {
    const fromFile = String.fromCharCode(97 + fromCol);
    const fromRank = 8 - fromRow;
    const toFile = String.fromCharCode(97 + toCol);
    const toRank = 8 - toRow;
    return `${fromFile}${fromRank}${toFile}${toRank}`;
}

// Highlight possible moves for selected piece
async function highlightPossibleMoves() {
    if (!selectedSquare) return;
    
    try {
        const response = await fetch(
            `${API_BASE}/legal_moves_for_square?game_id=${GAME_ID}&row=${selectedSquare.row}&col=${selectedSquare.col}`
        );
        const data = await response.json();
        
        data.moves.forEach(move => {
            const square = document.querySelector(
                `.square[data-row="${move.to.row}"][data-col="${move.to.col}"]`
            );
            if (square) {
                if (boardState[move.to.row][move.to.col]) {
                    square.classList.add('possible-capture');
                } else {
                    square.classList.add('possible-move');
                }
            }
        });
    } catch (error) {
        console.error('Error fetching legal moves:', error);
    }
}

// Make a move
async function makeMove(moveStr, toRow, toCol) {
    // Check if this is a pawn promotion
    const piece = boardState[selectedSquare.row][selectedSquare.col];
    if (piece && piece.type === 1 && (toRow === 0 || toRow === 7)) {
        // Show promotion modal
        return new Promise((resolve) => {
            pendingPromotion = { moveStr, toRow, toCol, resolve };
            showPromotionModal();
        });
    }
    
    return await executeMove(moveStr);
}

// Execute move (with optional promotion)
async function executeMove(moveStr, promotion = '') {
    try {
        const fullMove = moveStr + promotion;
        const response = await fetch(`${API_BASE}/move`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ game_id: GAME_ID, move: fullMove })
        });
        
        if (response.ok) {
            const data = await response.json();
            boardState = data.board;
            currentTurn = data.gameState.currentTurn;
            renderBoard();
            updateStatus(data.gameState);
            return true;
        } else {
            const error = await response.json();
            console.error('Invalid move:', error.message);
            alert('Invalid move!');
            return false;
        }
    } catch (error) {
        console.error('Error making move:', error);
        return false;
    }
}

// Show promotion modal
function showPromotionModal() {
    const modal = document.getElementById('promotionModal');
    modal.classList.add('show');
    
    const buttons = modal.querySelectorAll('.promo-btn');
    buttons.forEach(btn => {
        btn.onclick = () => {
            const piece = btn.dataset.piece;
            modal.classList.remove('show');
            if (pendingPromotion) {
                executeMove(pendingPromotion.moveStr, piece).then(() => {
                    pendingPromotion.resolve(true);
                    pendingPromotion = null;
                });
            }
        };
    });
}

// Update game status
function updateStatus(gameState) {
    const statusEl = document.getElementById('status');
    let statusText = '';
    
    if (gameState.gameOver) {
        if (gameState.inCheckmate) {
            statusText = `${currentTurn === 0 ? 'Black' : 'White'} wins by checkmate!`;
        } else if (gameState.inStalemate) {
            statusText = 'Stalemate - Draw!';
        }
    } else {
        statusText = `${currentTurn === 0 ? 'White' : 'Black'} to move`;
        if (gameState.inCheck) {
            statusText += ' (Check!)';
        }
    }
    
    statusEl.textContent = statusText;
}

// New game button
document.getElementById('newGameBtn').addEventListener('click', () => {
    initGame();
});

// Initialize on load
initGame();
