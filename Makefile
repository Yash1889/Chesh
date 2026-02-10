CXX = g++
CXXFLAGS = -std=c++11 -fPIC -Wall -Wextra -O2
LDFLAGS = -shared

SRCDIR = chess_engine
OBJDIR = build
SOURCES = $(SRCDIR)/chess.cpp
OBJECTS = $(OBJDIR)/chess.o
TARGET = $(OBJDIR)/libchess.so

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

$(OBJDIR)/chess.o: $(SRCDIR)/chess.cpp $(SRCDIR)/chess.h | $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

clean:
	rm -rf $(OBJDIR)
