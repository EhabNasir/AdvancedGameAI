//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#ifndef _CHESSPLAYER_H
#define _CHESSPLAYER_H

#include "ChessCommons.h"
#include "SDLGame/app.h"
#include <vector>

class ChessPlayer
{
	//--------------------------------------------------------------------------------------------------
public:
	ChessPlayer(app::context& context, COLOUR colour, vector<SDL_Point>* highlights, SDL_Point* selectedPiecePosition);
	virtual ~ChessPlayer();

	COLOUR		GetColour() { return mTeamColour; }
	TURNPHASE	GetTurnPhase() { return mTurnPhase; }

	//--------------------------------------------------------------------------------------------------
public:
	GAMESTATE		PreTurn(Board* currentBoard);
	virtual bool	TakeATurn(SDL_Point position, Board* currentBoard);
	void			EndTurn(Board* currentBoard);

	void			RenderPawnPromotion(app::context& context, app::render_pass& pass);

	//--------------------------------------------------------------------------------------------------
protected:
	bool MakeAMove(SDL_Point boardPosition, Board* currentBoard, bool appendToHistory = false);

	void GetNumberOfLivingPieces(Board* currentBoard);
	void GetPieceMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);
	vector<Move> GetAllMoveOptions(Board boardToTest, COLOUR teamColour);
	bool CheckMoveOptionValidityAndStoreMove(Move moveToCheck, COLOUR pieceColour, Board boardToTest, vector<Move>& moves);

	void GetPawnMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);
	void GetHorizontalAndVerticalMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);
	void GetDiagonalMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);
	void GetKnightMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);
	void GetKingMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves);

	void ClearEnPassant(Board* currentBoard);
	bool CheckForCheck(Board boardToTest, COLOUR teamColour);
	bool CheckForCheckmate(Board boardToTest, COLOUR teamColour);
	bool CheckForStalemate(Board boardToCheck, COLOUR teamColour);

	//--------------------------------------------------------------------------------------------------
protected:
	app::texture			mSelectAPieceTexture;
	SDL_Rect				mPawnPromotionDrawPosition;

	COLOUR					mTeamColour;
	std::vector<SDL_Point>* mHighlightPositions;		//Screen positioning, NOT board positioning.
	TURNPHASE				mTurnPhase;
	SDL_Point*				mSelectedPiecePosition = nullptr;

	int						mNumberOfLivingPieces;

	bool					mInCheck;
};


#endif //_CHESSPLAYER_H