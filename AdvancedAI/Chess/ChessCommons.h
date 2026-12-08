//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#ifndef CHESSCOMMONS_H
#define CHESSCOMMONS_H

#include "SDLGame/app.h"
#include "ChessConstants.h"

//--------------------------------------------------------------------------------------------------

enum MOVETYPE : uint8_t
{
	MOVE_PAWN = 1,
	TAKE_PIECE = 2,
	PAWN_TO_PROMOTE = 4,
	NONE = 0,
};
DEFINE_ENUM_FLAG_OPERATORS(MOVETYPE);

//--------------------------------------------------------------------------------------------------

enum TURNPHASE
{
	SELECT_A_PIECE = 0,
	SELECT_A_POSITION = 1,
	PAWN_PROMOTION
};

//--------------------------------------------------------------------------------------------------

enum PIECE
{
	PIECE_PAWN,
	PIECE_KNIGHT,
	PIECE_BISHOP,
	PIECE_ROOK,
	PIECE_QUEEN,
	PIECE_KING,

	PIECE_NONE
};

//--------------------------------------------------------------------------------------------------

enum COLOUR
{
	COLOUR_WHITE,
	COLOUR_BLACK,

	COLOUR_NONE
};

//--------------------------------------------------------------------------------------------------

struct BoardPiece
{
	PIECE   piece;
	COLOUR  colour;
	bool	canEnPassant;
	bool	hasMoved;			//Required for Castling move.

	BoardPiece()
	{
		piece		 = PIECE_NONE;
		colour		 = COLOUR_NONE;
		canEnPassant = false;
		hasMoved	 = false;
	};

	BoardPiece(PIECE type, COLOUR col)
	{
		piece		 = type;
		colour		 = col;
		canEnPassant = false;
		hasMoved	 = false;
	};

	BoardPiece(const BoardPiece& other)
	{
		canEnPassant = other.canEnPassant;
		colour = other.colour;
		hasMoved = other.hasMoved;
		piece = other.piece;
	}

	BoardPiece &operator= (const BoardPiece& rhs)
	{
		this->canEnPassant = rhs.canEnPassant;
		this->colour = rhs.colour;
		this->hasMoved = rhs.hasMoved;
		this->piece = rhs.piece;
	
		return *this;
	}
};

//--------------------------------------------------------------------------------------------------

struct Board
{
	int			score = 0;
	BoardPiece	currentLayout[8][8];
	int			stalemateCounter = 0;

	Board() = default;

	Board(const Board& other)
	{
		memcpy(this->currentLayout, other.currentLayout, sizeof(currentLayout));
		stalemateCounter = other.stalemateCounter;
		score = other.score;
	}
};

//--------------------------------------------------------------------------------------------------

struct Move
{
	uint8_t from_X;
	uint8_t from_Y;
	uint8_t to_X;
	uint8_t to_Y;
	int score;	//Required only for ordering moves.

	MOVETYPE type = NONE;
	PIECE promoteTo = PIECE_NONE; //Only used by AI player

	Move()
	{
	}

	Move(int fromX, int fromY, int toX, int toY, MOVETYPE moveType = NONE)
	{
		from_X = fromX;
		from_Y = fromY;
		to_X   = toX;
		to_Y   = toY;
		score  = 0;
		type = moveType;
	};

	Move(SDL_Point fromPosition, SDL_Point toPosition, MOVETYPE moveType = NONE, PIECE piecePromoteTo = PIECE_NONE)
	{
		from_X = (int)fromPosition.x;
		from_Y = (int)fromPosition.y;
		to_X = (int)toPosition.x;
		to_Y = (int)toPosition.y;
		score = 0;
		type = moveType;
		promoteTo = piecePromoteTo;
	};

	Move(const Move& other)
	{
		from_X = other.from_X;
		from_Y = other.from_Y;
		to_X = other.to_X;
		to_Y = other.to_Y;
		score = other.score;
		type = other.type;
		promoteTo = other.promoteTo;
	}
};

//--------------------------------------------------------------------------------------------------

enum GAMESTATE
{
	GAMESTATE_NORMAL    = 0,	//Numbers used for preTurnText
	GAMESTATE_CHECK     = 2,
	GAMESTATE_CHECKMATE = 3,
	GAMESTATE_STALEMATE = 4
};

//--------------------------------------------------------------------------------------------------

enum TURNSTATE
{
	TURNSTATE_PRE,
	TURNSTATE_PLAY,
	TURNSTATE_POST
};

//--------------------------------------------------------------------------------------------------

struct ChessMove
{
	Move   theMove;
	string startPosition;
	string endPosition;
};

//--------------------------------------------------------------------------------------------------

#endif //CHESSCOMMONS_H