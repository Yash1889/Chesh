#!/bin/bash
# Quick start script for the chess game

echo "Starting Chess Game Server..."
echo ""

# Check if library exists
if [ ! -f "build/libchess.so" ]; then
    echo "Building C++ chess engine..."
    make
    if [ $? -ne 0 ]; then
        echo "Build failed! Please check errors above."
        exit 1
    fi
    echo ""
fi

# Check if Python dependencies are installed
if ! python3 -c "import flask" 2>/dev/null; then
    echo "Installing Python dependencies..."
    pip3 install -r requirements.txt
    echo ""
fi

echo "Starting server on http://localhost:5000"
echo "Press Ctrl+C to stop"
echo ""

python3 server.py
