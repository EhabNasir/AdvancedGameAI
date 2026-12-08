//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#include "SDLGame/app.h"
#include "ChessMoveHistory.h"
#include "ChessCommons.h"
#include <iostream>
#include <string>

//Initialise the instance to null.
MoveHistory* MoveHistory::mInstance = NULL;

//--------------------------------------------------------------------------------------------------

MoveHistory::MoveHistory()
{
}

//--------------------------------------------------------------------------------------------------

MoveHistory::~MoveHistory()
{
	mInstance = NULL;
}

//--------------------------------------------------------------------------------------------------

MoveHistory* MoveHistory::Instance()
{
	if(!mInstance)
	{
		mInstance = new MoveHistory;
	}

	return mInstance;
}

//--------------------------------------------------------------------------------------------------

void MoveHistory::ClearRecordedMoves()
{
	mRecordedChessMoves.clear();
}

//--------------------------------------------------------------------------------------------------

void MoveHistory::StoreMove(SDL_Point fromBoardPosition, SDL_Point toBoardPosition)
{
	StoreMove(Move(fromBoardPosition, toBoardPosition));
}

//--------------------------------------------------------------------------------------------------

void MoveHistory::StoreMove(Move move)
{
	//Convert the positions passed in as moves and store in mRecordedChessMoves.
	ChessMove newMove;
	string fromMove = ConvertBoardPositionIntToLetter(move.from_X);
	fromMove += to_string(move.from_Y+1);

	string toMove = ConvertBoardPositionIntToLetter(move.to_X);
	toMove += to_string(move.to_Y+1);

	newMove.startPosition = fromMove;
	newMove.endPosition   = toMove;

	//We still want the original move stored.
	newMove.theMove = move;

	//Now do the recording.
	mRecordedChessMoves.push_back(newMove);

	OutputMove(newMove);
}

//--------------------------------------------------------------------------------------------------

bool MoveHistory::HasRecordedMoves()
{
	return mRecordedChessMoves.size() > 0;
}

//--------------------------------------------------------------------------------------------------

Move MoveHistory::GetLastMove()
{
	ChessMove chessMove = mRecordedChessMoves[mRecordedChessMoves.size()-1];
	return chessMove.theMove;
}

//--------------------------------------------------------------------------------------------------

string MoveHistory::ConvertBoardPositionIntToLetter(int numericalValue)
{
	switch(numericalValue)
	{
		case 0:	return "A";	break;
		case 1:	return "B";	break;
		case 2:	return "C";	break;
		case 3:	return "D";	break;
		case 4:	return "E";	break;
		case 5:	return "F";	break;
		case 6:	return "G";	break;
		case 7:	return "H";	break;
		default: return "X"; break;
	}
}

//--------------------------------------------------------------------------------------------------

void MoveHistory::OutputMove(ChessMove move)
{
	std::string output = move.startPosition + " -> " + move.endPosition;

	SDL_Log(output.c_str());
}

//--------------------------------------------------------------------------------------------------

void MoveHistory::OutputGameState(GAMESTATE gameState, COLOUR playerTurn)
{
	switch(gameState)
	{
		case GAMESTATE_NORMAL:
			break;

		case GAMESTATE_CHECK:
			if(playerTurn == COLOUR_WHITE)
				SDL_Log(" (WHITE in Check)");
			else if(playerTurn == COLOUR_BLACK)
				SDL_Log(" (BLACK in Check)");
			break;

		case GAMESTATE_CHECKMATE:
			if(playerTurn == COLOUR_WHITE)
			{
				SDL_Log(" (WHITE in Checkmate) \n ----------");
				SDL_Log("BLACK Wins\n----------");
			}
			else if(playerTurn == COLOUR_BLACK)
			{
				SDL_Log(" (BLACK in Checkmate)\n----------");
				SDL_Log("WHITE Wins\n----------");
			}
			break;

		case GAMESTATE_STALEMATE:
			SDL_Log("(Stalemate)\n----------");
			break;
	}
}

//--------------------------------------------------------------------------------------------------
