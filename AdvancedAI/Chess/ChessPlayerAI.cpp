//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#include "ChessPlayerAI.h"
#include <iostream>		//cout
#include <iomanip>		//Precision
#include <algorithm>	//Sort
#include "ChessConstants.h"
#include "ChessMoveHistory.h"

using namespace::std;

//--------------------------------------------------------------------------------------------------

//TODO
//Change these values as you see fit, add or remove values

const int kPawnScore		= 100;
const int kKnightScore		= 320;
const int kBishopScore		= 330;
const int kRookScore		= 500;
const int kQueenScore		= 900;
const int kKingScore		= 0;		//Since the king can never be removed from the board (only checkmated) it commonly has no material worth

//Whether in CHECK, CHECKMATE or STALEMATE.
const int kCheckScore		= 1;
const int kCheckmateScore	= 1000000;
const int kStalemateScore	= 0;	//Tricky one because sometimes you want this, sometimes you don't.

//Search depth in MiniMax Algorithm.
const unsigned int kSearchDepth = 3u;

//--------------------------------------------------------------------------------------------------

ChessPlayerAI::ChessPlayerAI(app::context & context, COLOUR colour, std::vector<SDL_Point>* highlights, SDL_Point* selectedPiecePosition)
	: ChessPlayer(context, colour, highlights, selectedPiecePosition)
{
	mOpponentColour = colour == COLOUR_WHITE ? COLOUR_BLACK : COLOUR_WHITE;
}

//--------------------------------------------------------------------------------------------------

ChessPlayerAI::~ChessPlayerAI()
{
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayerAI::MakeAMove(Move move, Board* chessBoard, bool appendToHistory /* default false as we don't want to track simulated moves*/)
{
	//Clear any previous en'Passant, any double moves this turn will add a new flag
	for (int x = 0; x < kBoardDimensions; x++)
	{
		for (int y = 0; y < kBoardDimensions; y++)
		{
			if (chessBoard->currentLayout[x][y].piece != PIECE_PAWN)
				continue;
				
			chessBoard->currentLayout[x][y].canEnPassant = false;
		}
	}

	//If this was an en'passant move the taken piece will not be in the square we moved to.
	if(chessBoard->currentLayout[move.from_X][move.from_Y].piece == PIECE_PAWN )
	{
		//If the pawn is on its start position and it double jumps, then en'passant may be available for opponent.
		if( (move.from_Y == 1 && move.to_Y == 3) ||
			(move.from_Y == 6 && move.to_Y == 4) )
		{
			chessBoard->currentLayout[move.from_X][move.from_Y].canEnPassant = true;
		}
	}

	//En'Passant removal of enemy pawn.
	//If our pawn moved into an empty position to the left or right, then must be En'Passant.
	if (move.from_X != move.to_X &&
		chessBoard->currentLayout[move.from_X][move.from_Y].piece == PIECE_PAWN &&
		chessBoard->currentLayout[move.to_X][move.to_Y].piece == PIECE_NONE)
	{
		//New COLUMN old ROW
		chessBoard->currentLayout[move.to_X][move.from_Y] = BoardPiece();
	}

	//CASTLING - Move the rook.
	if(chessBoard->currentLayout[move.from_X][move.from_Y].piece == PIECE_KING )
	{
		//Are we moving 2 spaces??? This indicates CASTLING.
		if( move.to_X-move.from_X == 2 )
		{
			//Moving 2 spaces to the right - Move the ROOK on the right into its new position.
			chessBoard->currentLayout[move.from_X+3][move.from_Y].hasMoved = true;
			chessBoard->currentLayout[move.from_X+1][move.from_Y] = chessBoard->currentLayout[move.from_X+3][move.from_Y];
			chessBoard->currentLayout[move.from_X+3][move.from_Y] = BoardPiece();
		}
		else if( move.to_X-move.from_X == -2 )
		{
			//Moving 2 spaces to the left - Move the ROOK on the left into its new position.
			//Move the piece into new position.
			chessBoard->currentLayout[move.from_X-4][move.from_Y].hasMoved = true;
			chessBoard->currentLayout[move.from_X-1][move.from_Y] = chessBoard->currentLayout[move.from_X-4][move.from_Y];
			chessBoard->currentLayout[move.from_X-4][move.from_Y] = BoardPiece();
		}
	}

	//Move the piece into new position.
	chessBoard->currentLayout[move.from_X][move.from_Y].hasMoved = true;
	chessBoard->currentLayout[move.to_X][move.to_Y] = chessBoard->currentLayout[move.from_X][move.from_Y];
	chessBoard->currentLayout[move.from_X][move.from_Y] = BoardPiece();

	//Record the move.
	if(appendToHistory) MoveHistory::Instance()->StoreMove(move);

	//Piece is in a new position.
	mSelectedPiecePosition->x = move.to_X;
	mSelectedPiecePosition->y = move.to_Y;

	//Check if we need to promote a pawn.
	if(move.type & PAWN_TO_PROMOTE)
	{
		//Time to promote
		PIECE newPieceType  = move.promoteTo;

		//Change the PAWN into the selected piece.
		chessBoard->currentLayout[move.to_X][move.to_Y].piece = newPieceType;
	}

	if (move.type & (MOVE_PAWN | TAKE_PIECE))
	{
		chessBoard->stalemateCounter = 0;
	}
	else
	{
		chessBoard->stalemateCounter++;
	}

	//Not finished turn yet.
	return true;
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayerAI::TakeATurn(SDL_Point, Board* currentBoard) //Clicks don't matter to the AI player so ignore them and take turn
{
	//This requests a list of the possible moves, from the board shared with the human player, for our pieces
	std::vector<Move> availableMoves = GetAllMoveOptions(*currentBoard, mTeamColour);
	
	//Maximise currently returns best score, how you retrieve the best move is up to you
	int bestScore = INT_MIN;
	Move bestMove = availableMoves[0];

	for (const Move& move : availableMoves)
	{
		Board next = *currentBoard;
		MakeAMove(move, &next);

		int score = Minimise(next, static_cast<int>(kSearchDepth) - 1);

		if (score > bestScore)
		{
			bestScore = score;
			bestMove = move;
		}
	}

	//SDL_Log will write to console or Visual Studio output on Release builds
	SDL_Log("Best move scored: %i", bestScore);

	//Simply play whatever is first in the list, then record to history as it will now be the opponents turn
	return MakeAMove(bestMove, currentBoard, true);
}

//--------------------------------------------------------------------------------------------------
int ChessPlayerAI::Maximise(Board board, int depth)
{
	if (depth == 0)
		return ScoreTheBoard(board);

	std::vector<Move> moves = GetAllMoveOptions(board, mTeamColour);

	if (moves.empty())
	{
		if (CheckForCheck(board, mTeamColour))
			return -kCheckmateScore - depth;

		return kStalemateScore;
	}

	int best = INT_MIN;

	for (const Move& move : moves)
	{
		Board next = board;
		MakeAMove(move, &next);

		int score = Minimise(next, depth - 1);

		if (score > best)
			best = score;
	}

	return best;
}

//--------------------------------------------------------------------------------------------------
int ChessPlayerAI::Minimise(Board board, int depth)
{
	if (depth == 0)
		return ScoreTheBoard(board);

	std::vector<Move> moves = GetAllMoveOptions(board, mOpponentColour);

	if (moves.empty())
	{
		if (CheckForCheck(board, mOpponentColour))
			return kCheckmateScore + depth;
		return kStalemateScore;
	}

	int best = INT_MAX;
	for (const Move& move : moves)
	{
		Board next = board;
		MakeAMove(move, &next);
		int score = Maximise(next, depth - 1);
		if (score < best)
			best = score;
	}

	return best;
}

//--------------------------------------------------------------------------------------------------
void ChessPlayerAI::OrderMoves(Board board, vector<Move>& moves, bool highToLow)
{
	//TODO
	//Only required if move ordering is implemented
}

//--------------------------------------------------------------------------------------------------

static int GetPieceValue(PIECE _piece)
{
	switch (_piece)
	{
		case PIECE_PAWN:   
			return kPawnScore;
		case PIECE_KNIGHT: 
			return kKnightScore;
		case PIECE_BISHOP: 
			return kBishopScore;
		case PIECE_ROOK:   
			return kRookScore;
		case PIECE_QUEEN:  
			return kQueenScore;
		case PIECE_KING:   
			return kKingScore;
		default:           
			return 0;
	}
}

int ChessPlayerAI::ScoreTheBoard(Board boardToScore)
{
	//TODO
	//It's advised to break the scoring down into sub functions
	//ScoreMaterial/ScorePositioning/ScoreOtherThing
	//return 0;

	int score = 0;

	for (int x = 0; x < kBoardDimensions; x++)
	{
		for (int y = 0; y < kBoardDimensions; y++)
		{
			const BoardPiece& p = boardToScore.currentLayout[x][y];
			if (p.piece == PIECE_NONE)
				continue;

			if (p.colour == mTeamColour)
				score += GetPieceValue(p.piece);
			else
				score -= GetPieceValue(p.piece);
		}
	}

	return score;
	//positive socre = good for Ai, negative = good for player
}

//--------------------------------------------------------------------------------------------------