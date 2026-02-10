#!/usr/bin/env python3
"""
Chess server using Flask to interface with C++ chess engine
"""

from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS
import ctypes
import os
import json

app = Flask(__name__, static_folder='web', static_url_path='')
CORS(app)

# Load the C++ library
lib_path = os.path.join(os.path.dirname(__file__), 'build', 'libchess.so')
if not os.path.exists(lib_path):
    raise FileNotFoundError(f"Chess library not found at {lib_path}. Please run 'make' first.")

lib = ctypes.CDLL(lib_path)

# Define C function signatures
lib.chess_create.restype = ctypes.c_void_p
lib.chess_destroy.argtypes = [ctypes.c_void_p]
lib.chess_reset.argtypes = [ctypes.c_void_p]
lib.chess_make_move.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.chess_make_move.restype = ctypes.c_int
lib.chess_get_board_json.argtypes = [ctypes.c_void_p]
lib.chess_get_board_json.restype = ctypes.c_char_p
lib.chess_get_game_state_json.argtypes = [ctypes.c_void_p]
lib.chess_get_game_state_json.restype = ctypes.c_char_p
lib.chess_get_legal_moves_json.argtypes = [ctypes.c_void_p]
lib.chess_get_legal_moves_json.restype = ctypes.c_char_p
lib.chess_get_legal_moves_for_square_json.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
lib.chess_get_legal_moves_for_square_json.restype = ctypes.c_char_p

# Store game instances (in production, use proper session management)
games = {}

def get_or_create_game(game_id):
    if game_id not in games:
        games[game_id] = lib.chess_create()
        lib.chess_reset(games[game_id])
    return games[game_id]

@app.route('/')
def index():
    return send_from_directory('web', 'index.html')

@app.route('/api/new_game', methods=['POST'])
def new_game():
    """Create a new game"""
    game_id = request.json.get('game_id', 'default')
    if game_id in games:
        lib.chess_destroy(games[game_id])
    games[game_id] = lib.chess_create()
    lib.chess_reset(games[game_id])
    return jsonify({'status': 'success', 'game_id': game_id})

@app.route('/api/board', methods=['GET'])
def get_board():
    """Get current board state"""
    game_id = request.args.get('game_id', 'default')
    board = get_or_create_game(game_id)
    
    board_json = lib.chess_get_board_json(board)
    game_state_json = lib.chess_get_game_state_json(board)
    
    board_data = json.loads(board_json.decode('utf-8'))
    game_state = json.loads(game_state_json.decode('utf-8'))
    
    return jsonify({
        'board': board_data,
        'gameState': game_state
    })

@app.route('/api/move', methods=['POST'])
def make_move():
    """Make a move"""
    data = request.json
    game_id = data.get('game_id', 'default')
    move_str = data.get('move')  # Format: "e2e4" or "e2e4q" for promotion
    
    board = get_or_create_game(game_id)
    
    move_bytes = move_str.encode('utf-8')
    result = lib.chess_make_move(board, move_bytes)
    
    if result:
        board_json = lib.chess_get_board_json(board)
        game_state_json = lib.chess_get_game_state_json(board)
        
        board_data = json.loads(board_json.decode('utf-8'))
        game_state = json.loads(game_state_json.decode('utf-8'))
        
        return jsonify({
            'status': 'success',
            'board': board_data,
            'gameState': game_state
        })
    else:
        return jsonify({'status': 'error', 'message': 'Invalid move'}), 400

@app.route('/api/legal_moves', methods=['GET'])
def get_legal_moves():
    """Get all legal moves"""
    game_id = request.args.get('game_id', 'default')
    board = get_or_create_game(game_id)
    
    moves_json = lib.chess_get_legal_moves_json(board)
    moves = json.loads(moves_json.decode('utf-8'))
    
    return jsonify({'moves': moves})

@app.route('/api/legal_moves_for_square', methods=['GET'])
def get_legal_moves_for_square():
    """Get legal moves for a specific square"""
    game_id = request.args.get('game_id', 'default')
    row = int(request.args.get('row'))
    col = int(request.args.get('col'))
    
    board = get_or_create_game(game_id)
    
    moves_json = lib.chess_get_legal_moves_for_square_json(board, row, col)
    moves = json.loads(moves_json.decode('utf-8'))
    
    return jsonify({'moves': moves})

if __name__ == '__main__':
    print("Starting Chess Server...")
    print("Make sure you've compiled the C++ library with 'make'")
    app.run(debug=True, host='0.0.0.0', port=5000)
