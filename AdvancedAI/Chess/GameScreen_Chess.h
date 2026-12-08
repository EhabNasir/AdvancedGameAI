//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#pragma once

#include "ChessCommons.h"
#include "ChessPlayer.h"
#include <vector>

class Texture2D;

class GameScreen_Chess
{
	//--------------------------------------------------------------------------------------------------
public:
	GameScreen_Chess(app::context& context);
	~GameScreen_Chess();

	void Render(app::context& context, app::render_pass& pass);
	void Update(app::context const& context, float const& delta_time);
	void OnInputEvent(app::context const& context, SDL_Event const& event);

	//--------------------------------------------------------------------------------------------------
private:
	void RenderBoard(app::render_pass& pass);
	void RenderPiece(app::render_pass& pass, BoardPiece boardPiece, SDL_Point position);
	void RenderHighlights(app::render_pass& pass);
	void RenderPreTurnText(app::render_pass& pass);

	//--------------------------------------------------------------------------------------------------
private:
	app::texture		 mBackgroundTexture;
	app::texture		 mWhitePiecesSpritesheet;
	app::texture		 mBlackPiecesSpritesheet;
	app::texture		 mSelectedPieceSpritesheet;
	app::texture		 mSquareHighlightSpritesheet;
	app::texture		 mPreviousMoveHighlightSpritesheet;
	app::texture		 mGameStateSpritesheet;
	Board* mChessBoard;

	ChessPlayer*	 mPlayers[2];
	COLOUR			 mPlayerTurn;
	bool			 mAIPlayerPlaying;

	SDL_Point		  mLastClickedLocation;
	SDL_Point		  mSelectedPiecePosition;
	vector<SDL_Point> mHighlightPositions;
	bool			  mHighlightsOn;
	Move* mLastMove;

	TURNSTATE		 mTurnState;
	GAMESTATE		 mGameState;
	float			 mPreTurnTextTimer;
};