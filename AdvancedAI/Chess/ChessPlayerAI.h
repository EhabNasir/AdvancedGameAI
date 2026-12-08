#pragma once

#include "ChessPlayer.h"
#include "ChessCommons.h"
#include "sdlgame/app.h"

class ChessPlayerAI : public ChessPlayer
{
//--------------------------------------------------------------------------------------------------
public:
	ChessPlayerAI(app::context & context, COLOUR colour, std::vector<SDL_Point>* highlights, SDL_Point* selectedPiecePosition);
	~ChessPlayerAI() override;

	bool TakeATurn(SDL_Point, Board* currentBoard) override;

//--------------------------------------------------------------------------------------------------
protected:
	int  Maximise(Board board, int depth);
	int  Minimise(Board board, int depth);
	bool MakeAMove(Move move, Board* board, bool appendToHistory = false);

	void OrderMoves(Board board, std::vector<Move>& moves, bool highToLow);

	int  ScoreTheBoard(Board boardToScore);

//--------------------------------------------------------------------------------------------------
private:
	COLOUR mOpponentColour = COLOUR_NONE; 
};
