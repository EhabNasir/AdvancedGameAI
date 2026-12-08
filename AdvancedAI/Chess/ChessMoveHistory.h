//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#ifndef _CHESS_MOVEMANAGER_H
#define _CHESS_MOVEMANAGER_H

#include "ChessCommons.h"
#include <vector>

//--------------------------------------------------------------------------------------------------

class MoveHistory
{
	//--------------------------------------------------------------------------------------------------

private:
	static MoveHistory* mInstance;
	std::vector<ChessMove> mRecordedChessMoves;
	//--------------------------------------------------------------------------------------------------

public:
	~MoveHistory();
	static MoveHistory* Instance();

	void ClearRecordedMoves();

	void StoreMove(SDL_Point fromBoardPosition, SDL_Point toBoardPosition);
	void StoreMove(Move move);

	bool HasRecordedMoves();
	Move GetLastMove();

	std::vector<ChessMove> GetMoveHistory() { return mRecordedChessMoves; }

	void OutputGameState(GAMESTATE gameState, COLOUR playerTurn);

	//--------------------------------------------------------------------------------------------------
private:
	MoveHistory();
	string ConvertBoardPositionIntToLetter(int numericalValue);
	void   OutputMove(ChessMove move);
};
//--------------------------------------------------------------------------------------------------

#endif //_CHESS_MOVEMANAGER_H
