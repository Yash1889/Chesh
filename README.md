# Chess Game

A full-featured chess game implementation with C++ engine and web interface, following chess.com rules exactly.

## Features

- **Complete chess rules implementation** (following chess.com rules exactly):
  - All piece movements (pawn, rook, bishop, knight, queen, king)
  - Castling (kingside and queenside) with proper validation
  - En passant capture
  - Pawn promotion (queen, rook, bishop, knight)
  - Check, checkmate, and stalemate detection
  - Move validation (prevents illegal moves that leave own king in check)
  - Proper turn management
- **Beautiful web interface** with:
  - Visual piece representation
  - Move highlighting
  - Check indication
  - Promotion dialog
- **C++ backend** for fast, efficient game logic
- **Python Flask server** for web API and C++ integration

## Requirements

- C++ compiler (g++ with C++11 support)
- Python 3.6+
- Make

## Installation

1. Install Python dependencies:
```bash
pip install -r requirements.txt
```

2. Compile the C++ chess engine:
```bash
make
```

## Running

### Quick Start
```bash
./start.sh
```

Or manually:

1. Compile the C++ engine:
```bash
make
```

2. Install Python dependencies (if not already installed):
```bash
pip install -r requirements.txt
```

3. Start the Flask server:
```bash
python3 server.py
```

4. Open your browser and navigate to:
```
http://localhost:5000
```

## Project Structure

```
chesh/
├── chess_engine/      # C++ chess engine
│   ├── chess.h        # Header file
│   └── chess.cpp      # Implementation
├── web/               # Web frontend
│   ├── index.html     # Main page
│   ├── style.css      # Styling
│   └── chess.js       # Client-side logic
├── build/             # Compiled library (created by make)
├── server.py          # Flask server
├── Makefile           # Build configuration
└── requirements.txt   # Python dependencies
```

## How to Play

1. Click on a piece to select it
2. Click on a highlighted square to move
3. For pawn promotion, choose the piece you want
4. Click "New Game" to start over

## Future Enhancements

- Move history and undo
- Computer AI opponent
- Reinforcement learning integration
- Game analysis
- PGN export/import
