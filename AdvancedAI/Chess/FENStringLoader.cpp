#include <string>
#include <sstream>
#include <cctype>
#include "FENStringLoader.h"

namespace FEN {

    COLOUR LoadFEN(Board& board, const std::string& fen)
    {
        // Clear the board first
        for (int x = 0; x < 8; ++x)
        {
            for (int y = 0; y < 8; ++y)
            {
                board.currentLayout[x][y] = BoardPiece();
            }
        }

        std::stringstream ss(fen);

        std::string piecePlacement;
        std::string sideToMove;
        std::string castling;
        std::string enPassant;
        std::string halfMoveClock;
        std::string fullMoveCounter;

        ss >> piecePlacement
            >> sideToMove
            >> castling
            >> enPassant
            >> halfMoveClock
            >> fullMoveCounter;

        //-------------------------------------------------------
        // Piece placement
        //-------------------------------------------------------

        int x = 0;
        int y = 0;

        for (char c : piecePlacement)
        {
            if (c == '/')
            {
                ++y;
                x = 0;
                continue;
            }

            if (std::isdigit(c))
            {
                x += (c - '0');
                continue;
            }

            PIECE piece = PIECE_NONE;
            COLOUR colour = std::isupper(c) ?
                COLOUR_WHITE :
                COLOUR_BLACK;

            switch (std::tolower(c))
            {
            case 'p': piece = PIECE_PAWN; break;
            case 'n': piece = PIECE_KNIGHT; break;
            case 'b': piece = PIECE_BISHOP; break;
            case 'r': piece = PIECE_ROOK; break;
            case 'q': piece = PIECE_QUEEN; break;
            case 'k': piece = PIECE_KING; break;

            }

            board.currentLayout[x][y] = BoardPiece(piece, colour);

            ++x;
        }

        //-------------------------------------------------------
        // Castling rights
        //-------------------------------------------------------

        // Assume all pieces have moved
        for (int file = 0; file < 8; ++file)
        {
            for (int rank = 0; rank < 8; ++rank)
            {
                board.currentLayout[file][rank].hasMoved = true;
            }
        }

        if (castling.find('K') != std::string::npos)
        {
            board.currentLayout[4][7].hasMoved = false; // White King
            board.currentLayout[7][7].hasMoved = false; // White H rook
        }

        if (castling.find('Q') != std::string::npos)
        {
            board.currentLayout[4][7].hasMoved = false; // White King
            board.currentLayout[0][7].hasMoved = false; // White A rook
        }

        if (castling.find('k') != std::string::npos)
        {
            board.currentLayout[4][0].hasMoved = false; // Black King
            board.currentLayout[7][0].hasMoved = false; // Black H rook
        }

        if (castling.find('q') != std::string::npos)
        {
            board.currentLayout[4][0].hasMoved = false; // Black King
            board.currentLayout[0][0].hasMoved = false; // Black A rook
        }

        //-------------------------------------------------------
        // En-passant
        //-------------------------------------------------------

        if (enPassant != "-")
        {
            int file = enPassant[0] - 'a';
            int rank = enPassant[1] - '0';

            int boardY = 8 - rank;

            // Black pawn that moved two squares
            if (boardY + 1 < 8)
            {
                BoardPiece& p = board.currentLayout[file][boardY + 1];

                if (p.piece == PIECE_PAWN &&
                    p.colour == COLOUR_BLACK)
                {
                    p.canEnPassant = true;
                }
            }

            // White pawn that moved two squares
            if (boardY - 1 >= 0)
            {
                BoardPiece& p = board.currentLayout[file][boardY - 1];

                if (p.piece == PIECE_PAWN &&
                    p.colour == COLOUR_WHITE)
                {
                    p.canEnPassant = true;
                }
            }
        }

        //-------------------------------------------------------
        // Halfmove clock
        //-------------------------------------------------------

        board.stalemateCounter = 0;

        if (!halfMoveClock.empty())
        {
            board.stalemateCounter = std::stoi(halfMoveClock);
        }

        return sideToMove == "w" ? COLOUR_WHITE : COLOUR_BLACK;
    }
};